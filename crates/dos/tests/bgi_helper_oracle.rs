//! Generated-input oracle coverage for the small recovered BGIOVR helpers.
//!
//! The golden gameplay session reaches only some of these entry points and
//! usually with one ordinary state. Entering the linked routines directly
//! makes boundary values, alternate branches, private writes, and exact
//! instruction prices repeatable evidence instead of assumptions.

use std::path::PathBuf;

const DRIVER_IMAGE_OFFSET: u16 = 0x2450;
const BLOCK_SEGMENT: u16 = 0x5000;
const DEVICE_STUB_SEGMENT: u16 = 0x5100;
const DEVICE_STUB: &[u8] = &[
    0x1E, 0x0E, 0x1F, // preserve DS and address the stub's capture area
    0xFF, 0x06, 0x00, 0x01, // increment call count
    0x89, 0x36, 0x02, 0x01, // capture SI
    0xA3, 0x04, 0x01, // capture AX
    0x89, 0x1E, 0x06, 0x01, // capture BX
    0x89, 0x0E, 0x08, 0x01, // capture CX
    0x89, 0x16, 0x0A, 0x01, // capture DX
    0x1F, 0xCB, // restore DS and return far
];
const DEVICE_RESULT_STUB: &[u8] = &[
    0x1E, 0x0E, 0x1F, // preserve DS and address the stub's capture area
    0xFF, 0x06, 0x00, 0x01, // increment call count
    0x89, 0x36, 0x02, 0x01, // capture SI
    0xA3, 0x04, 0x01, // capture AX
    0x89, 0x1E, 0x06, 0x01, // capture BX
    0x89, 0x0E, 0x08, 0x01, // capture CX
    0x89, 0x16, 0x0A, 0x01, // capture DX
    0x8B, 0x1E, 0x0C, 0x01, // return BX from the configured result
    0xA1, 0x0E, 0x01, // load the configured result segment
    0x8E, 0xC0, // return it in ES
    0x1F, 0xCB, // restore DS and return far
];

#[derive(Clone, Copy, Default)]
struct Registers {
    ax: u16,
    bx: u16,
    cx: u16,
    dx: u16,
    bp: u16,
    si: u16,
    di: u16,
    es: u16,
}

struct Case {
    name: &'static str,
    image_offset: u32,
    registers: Registers,
    bytes: Vec<(u16, u8)>,
    words: Vec<(u16, u16)>,
    block_mark: Option<u8>,
    block_bytes: Vec<(u16, u8)>,
    block_words: Vec<(u16, u16)>,
    driver_frame: bool,
    device_stub: bool,
    device_result: Option<(u16, u16)>,
    check_cost: bool,
    expected_buffer: Option<(u16, u16)>,
}

fn game_root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik")
}

fn case(name: &'static str, image_offset: u32) -> Case {
    Case {
        name,
        image_offset,
        registers: Registers {
            bp: 0x369C,
            si: 0x1357,
            di: 0x2468,
            es: BLOCK_SEGMENT,
            ..Registers::default()
        },
        bytes: Vec::new(),
        words: Vec::new(),
        block_mark: None,
        block_bytes: Vec::new(),
        block_words: Vec::new(),
        driver_frame: false,
        device_stub: false,
        device_result: None,
        check_cost: true,
        expected_buffer: None,
    }
}

#[test]
fn recovered_helpers_match_the_linked_overlay_on_generated_inputs() {
    let root = game_root();
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    let mut cases = Vec::new();

    cases.push(case("no-op vector", 0x24F7));
    cases.push(case("secondary no-op dispatch target", 0x24F8));

    let mut c = case("reserved complete dispatch target", 0x24FE);
    c.driver_frame = true;
    cases.push(c);

    let mut c = case("viewport offset wraps as a word", 0x25AC);
    c.registers.ax = 0x0020;
    c.registers.bx = 0xFFFF;
    c.words = vec![(0x84, 0xFFF0), (0x86, 0x0010)];
    cases.push(c);

    let mut c = case("draw colour stores the whole word", 0x2704);
    c.registers.ax = 0x12FE;
    c.words = vec![(0x9A, 0xA55A)];
    cases.push(c);

    let mut c = case("fill setting selects the default by low byte", 0x2713);
    c.registers.ax = 0x12FF;
    c.words = vec![(0x90, 0xA55A)];
    cases.push(c);

    let mut c = case("fill setting preserves a normal word", 0x2713);
    c.registers.ax = 0x1234;
    c.words = vec![(0x90, 0xA55A)];
    cases.push(c);

    let mut c = case("line style splits bytes and pattern", 0x2744);
    c.registers.ax = 0x12FE;
    c.registers.bx = 0xABCD;
    c.registers.cx = 0x3444;
    c.bytes = vec![(0x9E, 0xA5), (0x9F, 0x5A)];
    c.words = vec![(0xA1, 0x55AA)];
    cases.push(c);

    let mut c = case("clip rectangle stores all four bounds", 0x254D);
    c.registers.ax = 0xFFF6;
    c.registers.bx = 20;
    c.registers.cx = 639;
    c.registers.dx = 479;
    c.words = vec![
        (0x88, 0xA501),
        (0x8A, 0xA502),
        (0x8C, 0xA503),
        (0x8E, 0xA504),
    ];
    cases.push(c);

    let mut c = case("text metrics store BX and CX", 0x382A);
    c.registers.ax = 0xA5A5;
    c.registers.bx = 0x1234;
    c.registers.cx = 0x5678;
    c.words = vec![(0x1384, 0xA501), (0x1386, 0xA502)];
    cases.push(c);

    let mut c = case("text justification splits AH and AL", 0x2625);
    c.registers.ax = 0x0102;
    c.bytes = vec![(0x1382, 0xA5), (0x1383, 0x5A)];
    c.driver_frame = true;
    cases.push(c);

    let mut c = case("swap current and other points", 0x3729);
    c.words = vec![
        (0x1154, 0x1111),
        (0x1156, 0x2222),
        (0x1158, 0x3333),
        (0x115A, 0x4444),
    ];
    cases.push(c);

    let mut c = case("reset clip uses the active screen limits", 0x2541);
    c.words = vec![
        (0x7D, 799),
        (0x7F, 599),
        (0x88, 0xA501),
        (0x8A, 0xA502),
        (0x8C, 0xA503),
        (0x8E, 0xA504),
    ];
    cases.push(c);

    let mut c = case("set current position includes viewport origin", 0x255D);
    c.registers.ax = 0xFFF6;
    c.registers.bx = 20;
    c.words = vec![(0x84, 100), (0x86, 200), (0x300, 0xA501), (0x302, 0xA502)];
    cases.push(c);

    let mut c = case("offset second point leaves first untouched", 0x25C1);
    c.registers.ax = 10;
    c.registers.bx = 20;
    c.registers.cx = 0xFFF6;
    c.registers.dx = 30;
    c.words = vec![(0x84, 100), (0x86, 200)];
    cases.push(c);

    let mut c = case("offset both points", 0x25BE);
    c.registers.ax = 10;
    c.registers.bx = 20;
    c.registers.cx = 0xFFF6;
    c.registers.dx = 30;
    c.words = vec![(0x84, 100), (0x86, 200)];
    cases.push(c);

    let mut c = case("rectangle vector returns a surviving clipped bar", 0x25CB);
    c.registers.ax = 10;
    c.registers.bx = 20;
    c.registers.cx = 30;
    c.registers.dx = 40;
    c.bytes = vec![(0x92, 0)];
    c.words = vec![
        (0x84, 5),
        (0x86, 6),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
    ];
    c.driver_frame = true;
    cases.push(c);

    let mut c = case("rectangle vector consumes a rejected bar", 0x25CB);
    c.registers.ax = 700;
    c.registers.bx = 100;
    c.registers.cx = 800;
    c.registers.dx = 200;
    c.bytes = vec![(0x92, 0)];
    c.words = vec![
        (0x84, 0),
        (0x86, 0),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
    ];
    c.driver_frame = true;
    cases.push(c);

    let mut c = case("line vector delivers one clipped thin line", 0x25B5);
    c.registers.ax = 10;
    c.registers.bx = 20;
    c.registers.cx = 30;
    c.registers.dx = 40;
    c.bytes = vec![(0x92, 0), (0x9F, 1)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x84, 5),
        (0x86, 6),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("thin clipped-line helper delivers one visible line", 0x28A5);
    c.registers.ax = 10;
    c.registers.bx = 20;
    c.registers.cx = 30;
    c.registers.dx = 40;
    c.bytes = vec![(0x92, 0), (0x9F, 1)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
    ];
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("thin clipped-line helper rejects an invisible line", 0x28A5);
    c.registers.ax = 700;
    c.registers.bx = 100;
    c.registers.cx = 800;
    c.registers.dx = 200;
    c.bytes = vec![(0x92, 0), (0x9F, 1)];
    c.words = vec![(0x88, 0), (0x8A, 0), (0x8C, 639), (0x8E, 479)];
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "thick clipped-line helper draws three shallow parallel lines",
        0x28A5,
    );
    c.registers.ax = 10;
    c.registers.bx = 20;
    c.registers.cx = 40;
    c.registers.dx = 24;
    c.bytes = vec![(0x92, 1), (0x9F, 3)];
    c.words = vec![(0x70, 0), (0x72, DEVICE_STUB_SEGMENT), (0xB00, 2)];
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "thick clipped-line helper draws three steep parallel lines",
        0x28A5,
    );
    c.registers.ax = 10;
    c.registers.bx = 20;
    c.registers.cx = 14;
    c.registers.dx = 60;
    c.bytes = vec![(0x92, 1), (0x9F, 3)];
    c.words = vec![(0x70, 0), (0x72, DEVICE_STUB_SEGMENT), (0xB00, 2)];
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "thick clipped-line helper clips one shallow flank independently",
        0x28A5,
    );
    c.registers.ax = 10;
    c.registers.bx = 1;
    c.registers.cx = 40;
    c.registers.dx = 5;
    c.bytes = vec![(0x92, 0), (0x9F, 3)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
        (0xB00, 2),
    ];
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("line-to vector draws and moves the device", 0x2568);
    c.registers.ax = 30;
    c.registers.bx = 40;
    c.bytes = vec![(0x92, 0), (0x9F, 1)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x84, 5),
        (0x86, 6),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
        (0x300, 10),
        (0x302, 20),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "flood fill rejects a clipped seed without a device call",
        0x2584,
    );
    c.registers.ax = 700;
    c.registers.bx = 100;
    c.bytes = vec![(0x92, 0)];
    c.words = vec![
        (0x84, 0),
        (0x86, 0),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
    ];
    c.driver_frame = true;
    cases.push(c);

    let mut c = case("flood fill sends a visible seed to operation 44", 0x2584);
    c.registers.ax = 10;
    c.registers.bx = 20;
    c.bytes = vec![(0x92, 0)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x84, 5),
        (0x86, 6),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("operation 20 preserves the remembered point", 0x25D4);
    c.registers.ax = 1;
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x300, 0x1234),
        (0x302, 0x5678),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("operation 20 query returns the private buffer", 0x25D4);
    c.registers.ax = 0xFFFF;
    c.driver_frame = true;
    c.expected_buffer = Some((dos::hooks::IMAGE_SEGMENT + DRIVER_IMAGE_OFFSET / 16, 0x0304));
    cases.push(c);

    let mut c = case("polygon controller initializes buffered collection", 0x290D);
    c.registers.ax = 0;
    c.bytes = vec![(0x4AE, 0xA5)];
    c.words = vec![(0x4B1, 0xA501), (0x4B7, 0xA502)];
    c.check_cost = false;
    cases.push(c);

    let mut c = case("polygon vector selects direct point mode", 0x24F9);
    c.registers.ax = 4;
    c.bytes = vec![(0x4AE, 0xA5)];
    c.driver_frame = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "polygon direct fill appends its marker and dispatches",
        0x24F9,
    );
    c.registers.ax = 3;
    c.bytes = vec![(0x4AE, 1)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x78, 0x0600),
        (0x7A, BLOCK_SEGMENT),
        (0x4AF, 20),
        (0x4B1, 3),
        (0x4B3, 0x0400),
        (0x4B5, BLOCK_SEGMENT),
        (0x4B7, 3),
        (0x4B9, 10),
        (0x4BB, 20),
    ];
    c.block_words = vec![
        (0x0400, 10),
        (0x0402, 20),
        (0x0404, 30),
        (0x0406, 40),
        (0x0408, 50),
        (0x040A, 60),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "polygon outline walks buffered points and restores the pen",
        0x24F9,
    );
    c.registers.ax = 1;
    c.bytes = vec![(0x4AE, 1), (0x92, 1), (0x9F, 1)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x78, 0x0600),
        (0x7A, BLOCK_SEGMENT),
        (0x300, 0x1234),
        (0x302, 0x5678),
        (0x4AF, 20),
        (0x4B1, 2),
        (0x4B3, 0x0400),
        (0x4B5, BLOCK_SEGMENT),
        (0x4B7, 2),
        (0x4B9, 10),
        (0x4BB, 20),
    ];
    c.block_words = vec![(0x0400, 10), (0x0402, 20), (0x0404, 30), (0x0406, 40)];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "polygon outlined fill traces before dispatching the buffer",
        0x24F9,
    );
    c.registers.ax = 2;
    c.bytes = vec![(0x4AE, 1), (0x92, 1), (0x9F, 1), (0x0B02, 0)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x78, 0x0600),
        (0x7A, BLOCK_SEGMENT),
        (0x97, 180),
        (0x300, 0x1234),
        (0x302, 0x5678),
        (0x4AF, 20),
        (0x4B1, 3),
        (0x4B3, 0x0400),
        (0x4B5, BLOCK_SEGMENT),
        (0x4B7, 3),
        (0x4B9, 10),
        (0x4BB, 20),
    ];
    c.block_words = vec![
        (0x0400, 10),
        (0x0402, 20),
        (0x0404, 30),
        (0x0406, 40),
        (0x0408, 50),
        (0x040A, 60),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "bulk polygon outline offsets and traces every input point",
        0x24F9,
    );
    c.registers.ax = 6;
    c.registers.bx = 0x0200;
    c.registers.cx = 3;
    c.bytes = vec![(0x92, 1), (0x9F, 1)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x78, 0x0600),
        (0x7A, BLOCK_SEGMENT),
        (0x84, 100),
        (0x86, 200),
        (0x300, 0x1234),
        (0x302, 0x5678),
        (0x4AF, 20),
        (0x4B3, 0x0400),
        (0x4B5, BLOCK_SEGMENT),
    ];
    c.block_words = vec![
        (0x0200, 10),
        (0x0202, 20),
        (0x0204, 30),
        (0x0206, 40),
        (0x0208, 50),
        (0x020A, 60),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "bulk polygon fill closes and dispatches its triangle",
        0x24F9,
    );
    c.registers.ax = 7;
    c.registers.bx = 0x0200;
    c.registers.cx = 3;
    c.bytes = vec![(0x9A, 0)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x78, 0x0600),
        (0x7A, BLOCK_SEGMENT),
        (0x84, 100),
        (0x86, 200),
        (0x4AF, 20),
        (0x4B3, 0x0400),
        (0x4B5, BLOCK_SEGMENT),
    ];
    c.block_words = vec![
        (0x0200, 10),
        (0x0202, 20),
        (0x0204, 30),
        (0x0206, 40),
        (0x0208, 50),
        (0x020A, 60),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "polygon overflow reports minus six without dispatching",
        0x24F9,
    );
    c.registers.ax = 3;
    c.bytes = vec![(0x4AE, 1)];
    c.words = vec![
        (0x78, 0x0600),
        (0x7A, BLOCK_SEGMENT),
        (0x4AF, 3),
        (0x4B1, 3),
        (0x4B3, 0x0400),
        (0x4B5, BLOCK_SEGMENT),
        (0x4B7, 3),
        (0x4B9, 10),
        (0x4BB, 20),
    ];
    c.block_words = vec![
        (0x0400, 10),
        (0x0402, 20),
        (0x0404, 30),
        (0x0406, 40),
        (0x0408, 50),
        (0x040A, 60),
        (0x0600, 0xA55A),
    ];
    c.driver_frame = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "non-zero overlay installation query returns for device chaining",
        0x262F,
    );
    c.registers.ax = 1;
    c.driver_frame = true;
    cases.push(c);

    let mut c = case(
        "overlay installation patches the device and imports its screen mode",
        0x262F,
    );
    c.registers.bx = 0;
    c.registers.es = DEVICE_STUB_SEGMENT;
    c.registers.si = 0;
    c.bytes = vec![(0x6F, 0xA5), (0x7C, 0x5A), (0x92, 0xA5)];
    c.words = vec![
        (0x70, 0xA501),
        (0x72, 0xA502),
        (0x74, 0xA503),
        (0x76, 0xA504),
        (0x7D, 0xA505),
        (0x7F, 0xA506),
        (0x95, 0xA507),
        (0x97, 0xA508),
    ];
    c.block_words = vec![(0x0202, 639), (0x0204, 479), (0x020A, 640), (0x020C, 480)];
    c.driver_frame = true;
    c.device_stub = true;
    c.device_result = Some((BLOCK_SEGMENT, 0x0200));
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "mode initialization imports polygon storage and forwards command 2",
        0x26B9,
    );
    c.registers.bx = 0x0200;
    c.registers.si = 2;
    c.bytes = vec![(0x99, 0xA5)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x78, 0xA501),
        (0x7A, 0xA502),
        (0x4AF, 0xA503),
        (0x4B3, 0xA504),
        (0x4B5, 0xA505),
    ];
    c.block_words = vec![
        (0x020C, 0x03FE),
        (0x020E, BLOCK_SEGMENT),
        (0x0210, 120),
        (0x021A, 0x0600),
        (0x021C, BLOCK_SEGMENT),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("device-owned text style forwards command 36", 0x37F0);
    c.registers.ax = 0x0102;
    c.registers.bx = 3;
    c.registers.cx = 4;
    c.registers.dx = 5;
    c.bytes = vec![(0x6F, 1)];
    c.words = vec![(0x70, 0), (0x72, DEVICE_STUB_SEGMENT)];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "local default text style chooses an eight-pixel fallback",
        0x37F0,
    );
    c.registers.ax = 0;
    c.registers.bx = 0;
    c.registers.cx = 0;
    c.bytes = vec![(0x6F, 0), (0x7C, 0), (0x99, 0xA5)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x1380, 0xA501),
        (0x1384, 0xA502),
        (0x1386, 0xA503),
        (0x1388, 0xA504),
        (0x138A, 0xA505),
        (0x1588, 0xA506),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "local stroked text style loads its header and scales its metrics",
        0x37F0,
    );
    c.registers.ax = 0x0101;
    c.registers.bx = 2;
    c.registers.cx = 2;
    c.registers.dx = BLOCK_SEGMENT;
    c.bytes = vec![(0x6F, 0), (0x7C, 0), (0x99, 0xA5), (0x1560, 0xFF)];
    c.words = vec![
        (0x81, 10_000),
        (0x1380, 0xA501),
        (0x1384, 0xA502),
        (0x1386, 0xA503),
        (0x1388, 0xA504),
        (0x138A, 0xA505),
        (0x1474, 0x0608),
        (0x1586, 0xA506),
        (0x1588, 0xA507),
    ];
    c.block_bytes = vec![(0, b'+'), (1, 1), (4, b'A'), (8, 10), (10, 0)];
    c.block_words = vec![(5, 0x0020)];
    c.driver_frame = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "user text scale stores independent ratios and returns scaled span",
        0x3807,
    );
    c.registers.ax = 0x8000;
    c.registers.bx = 2;
    c.registers.cx = 3;
    c.registers.dx = 4;
    c.bytes = vec![(0x6F, 0), (0x157A, 12), (0x157C, 0)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x1384, 0xA501),
        (0x1386, 0xA502),
    ];
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "text measure returns to the device when uninstalled",
        0x2601,
    );
    c.registers.cx = 5;
    c.bytes = vec![(0x99, 0), (0x6F, 0)];
    c.driver_frame = true;
    cases.push(c);

    let mut c = case("text measure computes the default font extent", 0x2601);
    c.registers.cx = 5;
    c.bytes = vec![(0x99, 0), (0x6F, 1)];
    c.words = vec![(0x1384, 8), (0x1386, 16)];
    c.driver_frame = true;
    cases.push(c);

    let mut c = case("text measure finishes a stroked font extent", 0x2601);
    c.registers.bx = 0x0200;
    c.registers.cx = 3;
    c.bytes = vec![(0x99, 1)];
    c.bytes
        .extend([(0x1573, 4), (0x1576, b'A'), (0x157A, 250), (0x157C, 240)]);
    c.words = vec![
        (0x1562, 640),
        (0x1564, 8),
        (0x1566, 480),
        (0x1568, 6),
        (0x1586, 0),
        (0x1588, BLOCK_SEGMENT),
    ];
    c.block_bytes = vec![
        (24, 2),
        (25, 3),
        (26, 4),
        (27, 5),
        (0x0200, b'A'),
        (0x0201, b'B'),
        (0x0202, b'D'),
    ];
    c.driver_frame = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("empty text vector consumes no device operation", 0x25FB);
    c.registers.bx = 0x0200;
    c.registers.cx = 0xAB00;
    c.bytes = vec![(0x7C, 0), (0x99, 0)];
    c.driver_frame = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("default text vector moves then sends the string", 0x25FB);
    c.registers.bx = 0x0200;
    c.registers.cx = 3;
    c.bytes = vec![(0x7C, 0), (0x99, 0), (0x1381, 0), (0x1382, 0), (0x1383, 2)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x300, 100),
        (0x302, 200),
        (0x1384, 8),
        (0x1386, 16),
        (0x138A, 0),
    ];
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("empty text body clears CH and returns", 0x37DD);
    c.registers.cx = 0xAB00;
    cases.push(c);

    let mut c = case(
        "text mover applies justification before operation 8",
        0x38F8,
    );
    c.bytes = vec![(0x1381, 0), (0x1382, 1), (0x1383, 2), (0x138C, 5)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x300, 500),
        (0x302, 300),
        (0x1384, 8),
        (0x1386, 16),
        (0x138A, 0),
    ];
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "text sender suppresses a negative default-font start",
        0x392A,
    );
    c.bytes = vec![
        (0x7C, 0),
        (0x99, 0),
        (0x1382, 0),
        (0x1383, 0),
        (0x138A, 0),
        (0x138C, 3),
    ];
    c.words = vec![(0x300, 0xFFFF)];
    cases.push(c);

    let mut c = case(
        "text sender hands a device-owned font to operation 38",
        0x392A,
    );
    c.registers.bx = 0x0200;
    c.bytes = vec![
        (0x7C, 3),
        (0x99, 0xFF),
        (0x1382, 1),
        (0x1383, 2),
        (0x138A, 0xFF),
        (0x138C, 3),
    ];
    c.words = vec![(0x70, 0), (0x72, DEVICE_STUB_SEGMENT)];
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    for (name, point, clipping_off) in [
        ("visible point with clipping disabled", (0xFFFF, 0xFFFF), 1),
        ("visible point on bottom-right boundary", (639, 479), 0),
        ("point past unsigned right bound", (640, 100), 0),
        ("point past unsigned bottom bound", (100, 480), 0),
        ("negative point fails signed left bound", (0xFFFF, 100), 0),
        ("negative point fails signed top bound", (100, 0xFFFF), 0),
    ] {
        let mut c = case(name, 0x37AD);
        c.registers.ax = point.0;
        c.registers.bx = point.1;
        c.bytes = vec![(0x92, clipping_off)];
        c.words = vec![(0x88, 0), (0x8A, 0), (0x8C, 639), (0x8E, 479)];
        cases.push(c);
    }

    let mut c = case("prepared visible point returns to the dispatcher", 0x25A3);
    c.registers.ax = 0;
    c.registers.bx = 0;
    c.bytes = vec![(0x92, 0)];
    c.words = vec![
        (0x84, 10),
        (0x86, 20),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
    ];
    c.driver_frame = true;
    cases.push(c);

    let mut c = case("prepared clipped point exits the driver frame", 0x25A3);
    c.registers.ax = 700;
    c.registers.bx = 100;
    c.bytes = vec![(0x92, 0)];
    c.words = vec![
        (0x84, 0),
        (0x86, 0),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
    ];
    c.driver_frame = true;
    cases.push(c);

    let mut c = case("advance scaled X with signed product", 0x373E);
    c.registers.ax = 0xFFF6;
    c.words = vec![(0x1150, 3), (0x1152, 2), (0x1154, 1000), (0x1156, 10)];
    cases.push(c);

    let mut c = case("advance scaled Y with signed product", 0x374F);
    c.registers.ax = 100;
    c.words = vec![(0x1150, 3), (0x1152, 2), (0x1154, 10), (0x1156, 1000)];
    cases.push(c);

    for (name, size) in [
        ("text size table first entry", 0),
        ("text size table last entry", 10),
        ("text size clamps above table", 0xFFFF),
    ] {
        let mut c = case(name, 0x38DF);
        c.words = vec![(0x1388, size), (0x1470, 0x0201), (0x1470 + 20, 0xFEFD)];
        cases.push(c);
    }

    let mut c = case("pixel span scales through both ratios", 0x3AC1);
    c.bytes = vec![(0x157A, 250), (0x157C, 240)];
    c.words = vec![
        (0x1562, 640),
        (0x1564, 8),
        (0x1566, 480),
        (0x1568, 6),
        (0x158A, 0xA501),
        (0x158C, 0xA502),
    ];
    cases.push(c);

    let mut c = case(
        "stroke coordinate decodes a positive seven-bit value",
        0x3C56,
    );
    c.registers.ax = 0xAB3F;
    cases.push(c);

    let mut c = case("stroke coordinate sign-extends bit six", 0x3C56);
    c.registers.ax = 0xAB41;
    cases.push(c);

    let mut c = case("stroke X scaling preserves signed arithmetic", 0x3C6B);
    c.registers.ax = (-10i16) as u16;
    c.registers.dx = 0xFFFF;
    c.words = vec![(0x1562, 3), (0x1564, 2)];
    cases.push(c);

    let mut c = case(
        "unit stroke Y scaling preserves the incoming high word",
        0x3C82,
    );
    c.registers.ax = 123;
    c.registers.dx = 0xABCD;
    c.words = vec![(0x1566, 1), (0x1568, 1)];
    cases.push(c);

    let mut c = case("packed stroke point decodes and scales both axes", 0x3C41);
    c.registers.cx = 0x0A14;
    c.words = vec![(0x1562, 3), (0x1564, 2), (0x1566, 2), (0x1568, 1)];
    c.check_cost = false;
    cases.push(c);

    let mut c = case("stroked X alignment centres against measured width", 0x3CF2);
    c.bytes = vec![(0x92, 0), (0x1561, 0), (0x1590, 1)];
    c.words = vec![(0x300, 500), (0x302, 300), (0x158E, 40), (0x158C, 16)];
    cases.push(c);

    let mut c = case(
        "vertical stroked X alignment follows the alternate axis",
        0x3CF2,
    );
    c.bytes = vec![(0x92, 1), (0x1561, 1), (0x1590, 2)];
    c.words = vec![(0x300, 500), (0x302, 300), (0x158E, 40), (0x158C, 16)];
    cases.push(c);

    let mut c = case("stroked Y alignment centres against glyph height", 0x3D25);
    c.bytes = vec![(0x92, 0), (0x1561, 0), (0x1591, 1)];
    c.words = vec![(0x300, 500), (0x302, 300), (0x158E, 40), (0x158C, 16)];
    cases.push(c);

    let mut c = case("stroked glyph endpoint advances the renderer pen", 0x3D53);
    c.registers.ax = 10;
    c.registers.bx = 20;
    c.words = vec![(0x300, 500), (0x302, 300)];
    cases.push(c);

    let mut c = case(
        "stroked segment transforms, clips, and reaches operation 12",
        0x3D5E,
    );
    c.registers.ax = 0;
    c.registers.bx = 0;
    c.registers.cx = 10;
    c.registers.dx = 0;
    c.bytes = vec![(0x92, 0), (0x1561, 0)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
        (0x300, 100),
        (0x302, 200),
    ];
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("unknown stroked glyph clears its pen and returns", 0x3B36);
    c.registers.ax = u16::from(b'B');
    c.bytes = vec![(0x1573, 1), (0x1576, b'A'), (0x1579, 0)];
    c.words = vec![(0x1582, 0xA501), (0x1584, 0xA502)];
    cases.push(c);

    let glyph_program = [
        (16, 0),
        (17, 0),
        (18, 30),
        (0x20, 1),
        (0x21, 0x82),
        (0x22, 0x8A),
        (0x23, 20),
        (0x24, 0x9E),
        (0x25, 0xA8),
        (0x26, 0),
        (0x27, 0),
    ];

    let mut c = case("outline glyph moves, draws, and advances its pen", 0x3B36);
    c.registers.ax = u16::from(b'A');
    c.bytes = vec![
        (0x92, 0),
        (0x1561, 0),
        (0x1573, 1),
        (0x1576, b'A'),
        (0x1579, 0),
    ];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
        (0x300, 100),
        (0x302, 200),
        (0x1562, 1),
        (0x1564, 1),
        (0x1566, 1),
        (0x1568, 1),
        (0x1577, 0x20),
        (0x1586, 0),
        (0x1588, BLOCK_SEGMENT),
    ];
    c.block_bytes = glyph_program.to_vec();
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let filled_glyph_program = [
        (16, 0),
        (17, 0),
        (18, 30),
        (0x20, 0x80),
        (0x21, 0),
        (0x22, 0x8A),
        (0x23, 0),
        (0x24, 0x8A),
        (0x25, 10),
        (0x26, 0x80),
        (0x27, 10),
        (0x28, 0),
        (0x29, 0),
    ];

    let mut c = case(
        "filled glyph buffers a polygon and delivers operation 14",
        0x3B36,
    );
    c.registers.ax = u16::from(b'A');
    c.bytes = vec![(0x92, 0), (0x1573, 1), (0x1576, b'A'), (0x1579, 1)];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x78, 0x0600),
        (0x7A, BLOCK_SEGMENT),
        (0x300, 100),
        (0x302, 200),
        (0x4AF, 20),
        (0x4B3, 0x0400),
        (0x4B5, BLOCK_SEGMENT),
        (0x1562, 1),
        (0x1564, 1),
        (0x1566, 1),
        (0x1568, 1),
        (0x1577, 0x20),
        (0x1586, 0),
        (0x1588, BLOCK_SEGMENT),
    ];
    c.block_bytes = filled_glyph_program.to_vec();
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "outline renderer measures, draws, and restores line state",
        0x3C99,
    );
    c.registers.ax = 0;
    c.registers.bx = 0x0200;
    c.registers.cx = 1;
    c.bytes = vec![
        (0x92, 0),
        (0x9E, 3),
        (0x9F, 3),
        (0x1560, 1),
        (0x1561, 0),
        (0x1573, 1),
        (0x1576, b'A'),
        (0x1579, 0),
        (0x157A, 10),
        (0x157C, 0),
    ];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
        (0xA1, 0xFFFF),
        (0x300, 100),
        (0x302, 200),
        (0x1562, 1),
        (0x1564, 1),
        (0x1566, 1),
        (0x1568, 1),
        (0x1577, 0x20),
        (0x1586, 0),
        (0x1588, BLOCK_SEGMENT),
    ];
    c.block_bytes = glyph_program.to_vec();
    c.block_bytes.push((0x0200, b'A'));
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "stroked text vector composes mover and outline renderer",
        0x25FB,
    );
    c.registers.ax = 0;
    c.registers.bx = 0x0200;
    c.registers.cx = 1;
    c.bytes = vec![
        (0x7C, 0),
        (0x92, 0),
        (0x99, 0xFF),
        (0x9E, 3),
        (0x9F, 3),
        (0x1382, 0),
        (0x1383, 0),
        (0x1560, 1),
        (0x1561, 0),
        (0x1573, 1),
        (0x1576, b'A'),
        (0x1579, 0),
        (0x157A, 10),
        (0x157C, 0),
    ];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
        (0xA1, 0xFFFF),
        (0x300, 100),
        (0x302, 200),
        (0x138A, 0xFFFF),
        (0x1562, 1),
        (0x1564, 1),
        (0x1566, 1),
        (0x1568, 1),
        (0x1577, 0x20),
        (0x1586, 0),
        (0x1588, BLOCK_SEGMENT),
    ];
    c.block_bytes = glyph_program.to_vec();
    c.block_bytes.push((0x0200, b'A'));
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case(
        "filled stroked text vector composes colour, polygon, and restore",
        0x25FB,
    );
    c.registers.ax = 0;
    c.registers.bx = 0x0200;
    c.registers.cx = 1;
    c.bytes = vec![
        (0x7C, 0),
        (0x92, 0),
        (0x99, 0xFF),
        (0x9E, 3),
        (0x9F, 3),
        (0x1382, 0),
        (0x1383, 0),
        (0x1560, 1),
        (0x1561, 0),
        (0x1573, 1),
        (0x1576, b'A'),
        (0x1579, 1),
        (0x157A, 10),
        (0x157C, 0),
    ];
    c.words = vec![
        (0x70, 0),
        (0x72, DEVICE_STUB_SEGMENT),
        (0x78, 0x0600),
        (0x7A, BLOCK_SEGMENT),
        (0x88, 0),
        (0x8A, 0),
        (0x8C, 639),
        (0x8E, 479),
        (0x9A, 5),
        (0xA1, 0xFFFF),
        (0x300, 100),
        (0x302, 200),
        (0x4AF, 20),
        (0x4B3, 0x0400),
        (0x4B5, BLOCK_SEGMENT),
        (0x138A, 0xFFFF),
        (0x1562, 1),
        (0x1564, 1),
        (0x1566, 1),
        (0x1568, 1),
        (0x1577, 0x20),
        (0x1586, 0),
        (0x1588, BLOCK_SEGMENT),
    ];
    c.block_bytes = filled_glyph_program.to_vec();
    c.block_bytes.push((0x0200, b'A'));
    c.driver_frame = true;
    c.device_stub = true;
    c.check_cost = false;
    cases.push(c);

    let mut c = case("stroked text sums advances and scales both axes", 0x3AE3);
    c.registers.bx = 0x0200;
    c.registers.cx = 3;
    c.bytes = vec![(0x1573, 4), (0x1576, b'A'), (0x157A, 250), (0x157C, 240)];
    c.words = vec![
        (0x1562, 640),
        (0x1564, 8),
        (0x1566, 480),
        (0x1568, 6),
        (0x1586, 0),
        (0x1588, BLOCK_SEGMENT),
    ];
    c.block_bytes = vec![
        (24, 2),
        (25, 3),
        (26, 4),
        (27, 5),
        (0x0200, b'A'),
        (0x0201, b'B'),
        (0x0202, b'D'),
    ];
    cases.push(c);

    for (name, mark) in [
        ("marked block is remembered", b'+'),
        ("unmarked block is ignored", b'-'),
    ] {
        let mut c = case(name, 0x3AB2);
        c.registers.dx = BLOCK_SEGMENT;
        c.words = vec![(0x1588, 0xA55A)];
        c.block_mark = Some(mark);
        cases.push(c);
    }

    let mut c = case("horizontal left justification is a no-op", 0x395B);
    c.registers.bx = 500;
    c.bytes = vec![(0x1381, 0), (0x1382, 0), (0x138C, 5)];
    c.words = vec![(0x1384, 8), (0x1386, 16)];
    cases.push(c);

    let mut c = case("horizontal centred justification", 0x395B);
    c.registers.bx = 500;
    c.bytes = vec![(0x1381, 0), (0x1382, 1), (0x138C, 5)];
    c.words = vec![(0x1384, 8), (0x1386, 16)];
    cases.push(c);

    let mut c = case("vertical right justification uses line height", 0x395B);
    c.registers.bx = 500;
    c.bytes = vec![(0x1381, 1), (0x1382, 2), (0x138C, 5)];
    c.words = vec![(0x1384, 8), (0x1386, 16)];
    cases.push(c);

    let mut c = case("horizontal top justification is a no-op", 0x3982);
    c.registers.bx = 500;
    c.bytes = vec![(0x1381, 0), (0x1383, 2), (0x138C, 5)];
    c.words = vec![(0x1384, 8), (0x1386, 16)];
    cases.push(c);

    let mut c = case("vertical centred justification", 0x3982);
    c.registers.bx = 500;
    c.bytes = vec![(0x1381, 1), (0x1383, 1), (0x138C, 5)];
    c.words = vec![(0x1384, 8), (0x1386, 16)];
    cases.push(c);

    let mut c = case("normal viewport sorts both axes", 0x2500);
    c.registers.ax = 100;
    c.registers.bx = 200;
    c.registers.cx = 10;
    c.registers.dx = 20;
    c.words = vec![
        (0x7D, 639),
        (0x7F, 479),
        (0x84, 0xA501),
        (0x86, 0xA502),
        (0x88, 0xA503),
        (0x8A, 0xA504),
        (0x8C, 0xA505),
        (0x8E, 0xA506),
    ];
    cases.push(c);

    let mut c = case("unclipped viewport keeps origin and resets bounds", 0x2500);
    c.registers.ax = 0x800A;
    c.registers.bx = 20;
    c.registers.cx = 100;
    c.registers.dx = 200;
    c.words = vec![
        (0x7D, 639),
        (0x7F, 479),
        (0x84, 0xA501),
        (0x86, 0xA502),
        (0x88, 0xA503),
        (0x8A, 0xA504),
        (0x8C, 0xA505),
        (0x8E, 0xA506),
    ];
    cases.push(c);

    let mut c = case("invalid viewport resets bounds", 0x2500);
    c.registers.ax = 0;
    c.registers.bx = 0xFFFF;
    c.registers.cx = 100;
    c.registers.dx = 100;
    c.words = vec![
        (0x7D, 639),
        (0x7F, 479),
        (0x84, 0xA501),
        (0x86, 0xA502),
        (0x88, 0xA503),
        (0x8A, 0xA504),
        (0x8C, 0xA505),
        (0x8E, 0xA506),
    ];
    cases.push(c);

    let driver_segment = dos::hooks::IMAGE_SEGMENT + DRIVER_IMAGE_OFFSET / 16;
    let data = x86::linear(driver_segment, 0);
    let stack_segment = machine.cpu.seg[x86::SS];
    let stack_top = machine.cpu.gpr[x86::SP].wrapping_sub(0x80);

    let mut failures = Vec::new();
    let mut cost_failures = Vec::new();
    for c in cases {
        machine.cpu.seg[x86::CS] = driver_segment;
        machine.cpu.seg[x86::DS] = driver_segment;
        machine.cpu.seg[x86::SS] = stack_segment;
        machine.cpu.ip = (c.image_offset as u16).wrapping_sub(DRIVER_IMAGE_OFFSET);
        machine.cpu.gpr[x86::SP] = stack_top;
        machine.cpu.gpr[x86::AX] = c.registers.ax;
        machine.cpu.gpr[x86::BX] = c.registers.bx;
        machine.cpu.gpr[x86::CX] = c.registers.cx;
        machine.cpu.gpr[x86::DX] = c.registers.dx;
        machine.cpu.gpr[x86::BP] = c.registers.bp;
        machine.cpu.gpr[x86::SI] = c.registers.si;
        machine.cpu.gpr[x86::DI] = c.registers.di;
        machine.cpu.seg[x86::ES] = c.registers.es;
        let stack = x86::linear(stack_segment, stack_top);
        machine.mem.write16(stack, 0x0008);
        if c.driver_frame {
            machine.mem.write16(stack + 2, 0xBEEF);
            machine.mem.write16(stack + 4, 0x6000);
            machine.mem.write16(stack + 6, 0x7000);
            machine.mem.write16(stack + 8, 0x6100);
        }
        for (offset, value) in c.bytes {
            machine.mem.write8(data + u32::from(offset), value);
        }
        for (offset, value) in c.words {
            machine.mem.write16(data + u32::from(offset), value);
        }
        if let Some(mark) = c.block_mark {
            machine.mem.write8(x86::linear(BLOCK_SEGMENT, 0), mark);
        }
        for (offset, value) in c.block_bytes {
            machine
                .mem
                .write8(x86::linear(BLOCK_SEGMENT, offset), value);
        }
        for (offset, value) in c.block_words {
            machine
                .mem
                .write16(x86::linear(BLOCK_SEGMENT, offset), value);
        }
        if c.device_stub {
            let stub = x86::linear(DEVICE_STUB_SEGMENT, 0);
            let code = if c.device_result.is_some() {
                DEVICE_RESULT_STUB
            } else {
                DEVICE_STUB
            };
            for (index, byte) in code.iter().copied().enumerate() {
                machine.mem.write8(stub + index as u32, byte);
            }
            for offset in (0x100..0x110).step_by(2) {
                machine.mem.write16(stub + offset, 0);
            }
            if let Some((segment, offset)) = c.device_result {
                machine.mem.write16(stub + 0x10C, offset);
                machine.mem.write16(stub + 0x10E, segment);
            }
        }

        let hook = machine
            .hook_here()
            .unwrap_or_else(|| panic!("hook not installed for {}", c.name));
        machine.last_port_cost = None;
        let comparison = machine.shadow_call(&hook);
        if !comparison.agreed() {
            failures.push(format!("{}: {}", c.name, comparison.differences.join("; ")));
        }
        let port_cost = machine
            .last_port_cost
            .take()
            .unwrap_or(hook.function.instruction_cost);
        if c.check_cost && comparison.original_instructions != port_cost {
            cost_failures.push(format!(
                "{}: original {}, port {}",
                c.name, comparison.original_instructions, port_cost
            ));
        }
        if let Some((segment, offset)) = c.expected_buffer {
            assert_eq!(
                (machine.cpu.seg[x86::ES], machine.cpu.gpr[x86::BX]),
                (segment, offset),
                "{} returned the wrong far buffer",
                c.name
            );
        }
    }

    assert!(
        failures.is_empty(),
        "BGIOVR helper behavior diverged:\n  {}",
        failures.join("\n  ")
    );
    assert!(
        cost_failures.is_empty(),
        "BGIOVR helper instruction costs diverged:\n  {}",
        cost_failures.join("\n  ")
    );
}
