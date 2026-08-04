//! Generated-input oracle coverage for recovered GRAPH public wrappers.
//!
//! GRAPH is the public half of Borland's BGI library. Most of its drawing
//! functions only translate C arguments into the private register protocol and
//! call the installed driver. A synthetic far routine records that boundary,
//! so the original executable and the Rust ports can be compared without a
//! display, a real BGI driver operation, or manual screenshots.

use std::path::PathBuf;

const DRIVER_BLOCK_OFFSET: u32 = 0x1C2;
const DRIVER_DISPATCH_OFFSET: u16 = 0x231;
const DRIVER_STATE_SEGMENT: u16 = 0x5000;
const DRIVER_STUB_SEGMENT: u16 = 0x5100;
const BLOCK_SEGMENT: u16 = 0x5200;
const FLOOD_STUB_SEGMENT: u16 = 0x5500;
const MODE_STUB_OFFSET: u16 = 0x1000;

// Capture SI, AX, BX, CX, DX and ES, retain every operation number at 0140
// onward, then install configured output registers.
// The recorder lives in its own segment, so it does not depend on the DS the
// GRAPH wrapper deliberately points at the driver's state.
const DRIVER_STUB: &[u8] = &[
    0x1E, 0x0E, 0x1F, // preserve DS and address the stub's capture area
    0xFF, 0x06, 0x00, 0x01, // increment call count
    0x89, 0x36, 0x02, 0x01, // capture SI
    0xA3, 0x04, 0x01, // capture AX
    0x89, 0x1E, 0x06, 0x01, // capture BX
    0x89, 0x0E, 0x08, 0x01, // capture CX
    0x89, 0x16, 0x0A, 0x01, // capture DX
    0x8C, 0x06, 0x0C, 0x01, // capture ES
    0xA1, 0x00, 0x01, // mov ax,[0100]
    0x8B, 0xD8, // mov bx,ax
    0xD1, 0xE3, // shl bx,1
    0x8B, 0x36, 0x02, 0x01, // mov si,[0102]
    0x89, 0xB7, 0x3E, 0x01, // mov [bx+013E],si
    0xA1, 0x20, 0x01, // configured AX
    0x8B, 0x1E, 0x22, 0x01, // configured BX
    0x8B, 0x0E, 0x24, 0x01, // configured CX
    0x8B, 0x16, 0x26, 0x01, // configured DX
    0x8E, 0x06, 0x28, 0x01, // configured ES
    0x1F, 0xCB, // restore DS and return far
];

// Flood fill alone needs to prove which stack the driver sees. This prefix
// records entry SS:SP before the common recorder pushes anything.
const FLOOD_STUB_PREFIX: &[u8] = &[
    0x2E, 0x8C, 0x16, 0x0E, 0x01, // capture entry SS through CS
    0x2E, 0x89, 0x26, 0x10, 0x01, // capture entry SP through CS
];

// The mode descriptor returned for imagesize contains a callback offset at
// offset eight. The descriptor's segment supplies the far call's code segment.
// Record that the indirect call happened, return the configured scanline
// multiplier in AX, and do not depend on the caller's DS.
const MODE_STUB: &[u8] = &[
    0x2E, 0xFF, 0x06, 0x00, 0x01, // inc word ptr cs:[0100]
    0x2E, 0xA3, 0x04, 0x01, // mov cs:[0104],ax
    0x2E, 0x89, 0x36, 0x06, 0x01, // mov cs:[0106],si
    0x2E, 0x89, 0x3E, 0x08, 0x01, // mov cs:[0108],di
    0xBE, 0xAA, 0xAA, // mov si,AAAA
    0xBF, 0xBB, 0xBB, // mov di,BBBB
    0x2E, 0xA1, 0x02, 0x01, // mov ax,cs:[0102]
    0xCB, // retf
];

const INITIAL_AX: u16 = 0xA1A2;
const INITIAL_BX: u16 = 0xB1B2;
const INITIAL_CX: u16 = 0xC1C2;
const INITIAL_DX: u16 = 0xD1D2;
const INITIAL_ES: u16 = 0xE1E2;

#[derive(Clone, Copy)]
enum ExpectedReturn {
    None,
    Word(u16),
    Far(u16, u16),
}

struct Case {
    name: &'static str,
    image_offset: u32,
    args: Vec<u16>,
    driver_outputs: [u16; 5],
    expected_capture: [u16; 6],
    expected_return: ExpectedReturn,
}

fn game_root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik")
}

fn outputs() -> [u16; 5] {
    [0x1111, 0x2222, 0x3333, 0x4444, 0x5555]
}

#[test]
fn recovered_graph_wrappers_match_the_executable_register_protocol() {
    let root = game_root();
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    let cases = vec![
        Case {
            name: "postdevice forwards command six without inventing arguments",
            image_offset: 0x1A4D,
            args: vec![],
            driver_outputs: outputs(),
            expected_capture: [
                6, INITIAL_AX, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES,
            ],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "graphdefaults installs the complete active-driver defaults",
            image_offset: 0x0A39,
            args: vec![],
            driver_outputs: [0x1111, 0x0300, 15, 0x4444, BLOCK_SEGMENT],
            expected_capture: [8, 0, 0, 0, 0x4444, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "initgraph reports an explicit failed autodetection",
            image_offset: 0x0B29,
            args: vec![0x0A10, BLOCK_SEGMENT, 0x0A20, BLOCK_SEGMENT, 0, 0],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public setgraphmode ignores calls during registry transition",
            image_offset: 0x0F28,
            args: vec![4],
            driver_outputs: [0x1111, 0x0300, 15, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public setgraphmode rejects a mode above the driver maximum",
            image_offset: 0x0F28,
            args: vec![8],
            driver_outputs: [0x1111, 0x0300, 15, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public setgraphmode copies state and installs defaults",
            image_offset: 0x0F28,
            args: vec![4],
            driver_outputs: [0x1111, 0x0300, 15, 0x4444, BLOCK_SEGMENT],
            expected_capture: [8, 0, 0, 0, 0x4444, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public setgraphmode rotates an active driver image",
            image_offset: 0x0F28,
            args: vec![4],
            driver_outputs: [0x1111, 0x0300, 15, 0x4444, BLOCK_SEGMENT],
            expected_capture: [8, 0, 0, 0, 0x4444, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "closegraph reports an inactive graphics session",
            image_offset: 0x0FF9,
            args: vec![],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "closegraph restores video and clears unallocated state",
            image_offset: 0x0FF9,
            args: vec![],
            driver_outputs: outputs(),
            expected_capture: [6, 0x47F3, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "settextstyle selects the default font without registry work",
            image_offset: 0x17EC,
            args: vec![0, 2, 3],
            driver_outputs: outputs(),
            expected_capture: [0x24, 0x0200, 18, 24, 0xD103, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "settextstyle lets a raster driver accept its own font number",
            image_offset: 0x17EC,
            args: vec![3, 2, 2],
            driver_outputs: outputs(),
            expected_capture: [0x24, 0x0203, 12, 16, 0xD102, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "settextstyle rejects an invalid font number and falls back",
            image_offset: 0x17EC,
            args: vec![0xFFFF, 1, 7],
            driver_outputs: outputs(),
            expected_capture: [0x24, 0x0100, 6, 8, 0xD101, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "settextstyle keeps the already-current font",
            image_offset: 0x17EC,
            args: vec![2, 1, 4],
            driver_outputs: outputs(),
            expected_capture: [0x24, 0x0102, 24, 32, 0xD104, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "settextstyle selects the already-loaded font image",
            image_offset: 0x17EC,
            args: vec![2, 1, 4],
            driver_outputs: outputs(),
            expected_capture: [0x24, 0x0102, 24, 32, 4, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "settextstyle selects a resident registered font image",
            image_offset: 0x17EC,
            args: vec![3, 2, 2],
            driver_outputs: outputs(),
            expected_capture: [0x24, 0x0203, 12, 16, 2, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "installdevice resets text mode and selects the built-in BGI address",
            image_offset: 0x1A64,
            args: vec![0x0600, BLOCK_SEGMENT],
            driver_outputs: [0x1111, 0x0400, 0x3333, 0x4444, 0x5400],
            expected_capture: [0, 0, 0x0700, 0x0702, INITIAL_DX, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "reinstalldevice marks a caller workspace and caps driver five",
            image_offset: 0x1A69,
            args: vec![0x0600, BLOCK_SEGMENT],
            driver_outputs: [0x1111, 0x0400, 0x3333, 0x4444, 0x5400],
            expected_capture: [0, 0x0100, 0x0600, 0x0302, INITIAL_DX, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "initdevice retains and activates the caller workspace",
            image_offset: 0x1CFF,
            args: vec![0x0600, BLOCK_SEGMENT],
            driver_outputs: outputs(),
            expected_capture: [2, INITIAL_AX, 0x0600, INITIAL_CX, INITIAL_DX, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "setgraphmode reinstalls a valid mode then activates its workspace",
            image_offset: 0x1AD9,
            args: vec![4],
            driver_outputs: outputs(),
            expected_capture: [2, BLOCK_SEGMENT, 0x0600, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "restorecrtmode closes an auto device without a BIOS restore",
            image_offset: 0x1B0F,
            args: vec![],
            driver_outputs: outputs(),
            expected_capture: [
                6, INITIAL_AX, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES,
            ],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public restorecrtmode rotates the saved image when active is null",
            image_offset: 0x0FCB,
            args: vec![],
            driver_outputs: outputs(),
            expected_capture: [6, 0x47F3, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public restorecrtmode preserves a nonnull active image",
            image_offset: 0x0FCB,
            args: vec![],
            driver_outputs: outputs(),
            expected_capture: [6, 0x47F3, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "autodetect maps the emulated VGA through BIOS configuration",
            image_offset: 0x1C5B,
            args: vec![
                0x0A00,
                BLOCK_SEGMENT,
                0x0A10,
                BLOCK_SEGMENT,
                0x0A20,
                BLOCK_SEGMENT,
            ],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "autodetect maps an explicit driver and its default mode",
            image_offset: 0x1C5B,
            args: vec![
                0x0A50,
                BLOCK_SEGMENT,
                0x0A30,
                BLOCK_SEGMENT,
                0x0A40,
                BLOCK_SEGMENT,
            ],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "autodetect preserves a negative explicit driver request",
            image_offset: 0x1C5B,
            args: vec![
                0x0A80,
                BLOCK_SEGMENT,
                0x0A60,
                BLOCK_SEGMENT,
                0x0A70,
                BLOCK_SEGMENT,
            ],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "detectgraph reports VGA while preserving the selected internal driver",
            image_offset: 0x1CC2,
            args: vec![0x0A10, BLOCK_SEGMENT, 0x0A20, BLOCK_SEGMENT],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "lineto forwards its point through command ten",
            image_offset: 0x1D58,
            args: vec![0xFFF6, 20],
            driver_outputs: outputs(),
            expected_capture: [0x0A, 0xFFF6, 20, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public moverel moves from the remembered GRAPHC point",
            image_offset: 0x11EB,
            args: vec![5, 0xFFF6],
            driver_outputs: outputs(),
            expected_capture: [8, 105, 190, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "clearviewport restores a fixed fill after painting black",
            image_offset: 0x1151,
            args: vec![],
            driver_outputs: [0x1111, 0x2222, 15, 0x4444, 0x5555],
            expected_capture: [8, 0, 0, 7, 0x4444, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "clearviewport reinstalls a caller-supplied fill pattern",
            image_offset: 0x1151,
            args: vec![],
            driver_outputs: [0x1111, 0x2222, 15, 0x4444, 0x5555],
            expected_capture: [8, 0, 0, 15, 0x4444, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public lineto draws then moves to its absolute point",
            image_offset: 0x1285,
            args: vec![300, 400],
            driver_outputs: outputs(),
            expected_capture: [8, 300, 400, 400, 0x4444, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public linerel redraws its target after the first callback",
            image_offset: 0x12AA,
            args: vec![5, 0xFFF6],
            driver_outputs: outputs(),
            expected_capture: [8, 105, 190, 190, 0x4444, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public getmodename copies the private C string into stable storage",
            image_offset: 0x1261,
            args: vec![4],
            driver_outputs: [0x1111, 0x0200, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0, 0x0402, INITIAL_BX, 4, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::Far(0x47F3, 0x0479),
        },
        Case {
            name: "public getmodename preserves an empty private C string",
            image_offset: 0x1261,
            args: vec![0],
            driver_outputs: [0x1111, 0x0200, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0, 0x0402, INITIAL_BX, 0, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::Far(0x47F3, 0x0479),
        },
        Case {
            name: "public arc scales its vertical radius and draws an outline",
            image_offset: 0x147D,
            args: vec![100, 200, 30, 240, 12],
            driver_outputs: outputs(),
            expected_capture: [0x14, 30, 240, 12, 16, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public circle expands to a complete scaled arc",
            image_offset: 0x14A7,
            args: vec![100, 200, 12],
            driver_outputs: outputs(),
            expected_capture: [0x14, 0, 360, 12, 16, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public pieslice scales its radius and selects filled sector",
            image_offset: 0x1508,
            args: vec![100, 200, 30, 240, 12],
            driver_outputs: outputs(),
            expected_capture: [0x16, 30, 240, 12, 16, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public setpalette stores and forwards a nonzero entry",
            image_offset: 0x162A,
            args: vec![2, 0x1234],
            driver_outputs: outputs(),
            expected_capture: [0x1A, 2, 0x1234, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public setpalette clears the shadow background for entry zero",
            image_offset: 0x162A,
            args: vec![0, 7],
            driver_outputs: outputs(),
            expected_capture: [0x1A, 0, 7, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public setpalette rejects updates while the registry is inactive",
            image_offset: 0x162A,
            args: vec![3, 7],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public setpalette rejects an index beyond the palette",
            image_offset: 0x162A,
            args: vec![16, 7],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public setpalette rejects a negative colour",
            image_offset: 0x162A,
            args: vec![2, 0xFFFF],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "drawpoly selects outline mode and passes the far array",
            image_offset: 0x1D98,
            args: vec![3, 0x0200, BLOCK_SEGMENT],
            driver_outputs: outputs(),
            expected_capture: [0x0E, 6, 0x0200, 3, INITIAL_DX, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "fillpoly selects fill mode and passes the far array",
            image_offset: 0x1DB8,
            args: vec![4, 0x0240, BLOCK_SEGMENT],
            driver_outputs: outputs(),
            expected_capture: [0x0E, 7, 0x0240, 4, INITIAL_DX, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "bar forwards all four rectangle coordinates",
            image_offset: 0x1DD8,
            args: vec![1, 2, 300, 400],
            driver_outputs: outputs(),
            expected_capture: [0x12, 1, 2, 300, 400, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "bar3d sorts signed corners before its second dispatch",
            image_offset: 0x1DFB,
            args: vec![300, 20, 10, 200, 7, 0x12FE],
            driver_outputs: outputs(),
            expected_capture: [0x10, 300, 20, 7, 0x00FE, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "ellipse moves then dispatches its angular span",
            image_offset: 0x1E3C,
            args: vec![100, 200, 30, 240, 12, 8],
            driver_outputs: outputs(),
            expected_capture: [0x14, 30, 240, 12, 8, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "filled ellipse fills and traces a complete outline",
            image_offset: 0x1E6C,
            args: vec![100, 200, 12, 8],
            driver_outputs: outputs(),
            expected_capture: [0x14, 0, 360, 12, 8, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "sector moves then dispatches its filled angular span",
            image_offset: 0x1EA9,
            args: vec![100, 200, 30, 240, 12, 8],
            driver_outputs: outputs(),
            expected_capture: [0x16, 30, 240, 12, 8, 0x5555],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "getarccoords copies all six words returned by the driver",
            image_offset: 0x1ED9,
            args: vec![0x0400, BLOCK_SEGMENT],
            driver_outputs: [0x1111, 0x0300, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0x14, 0xFFFF, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "imagesize follows the mode callback and uses inclusive extents",
            image_offset: 0x1C0A,
            args: vec![10, 20, 30, 40],
            driver_outputs: [0x1111, 0x0300, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0x32, 3, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::Word(0x13B6),
        },
        Case {
            name: "public imagesize preserves the GRAPH callback result",
            image_offset: 0x168B,
            args: vec![10, 20, 30, 40],
            driver_outputs: [0x1111, 0x0300, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0x32, 3, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::Word(0x13B6),
        },
        Case {
            name: "getmoderange asks GRAPH for the current driver's maximum",
            image_offset: 0x077F,
            args: vec![0xFFFF, 0x0A00, BLOCK_SEGMENT, 0x0A10, BLOCK_SEGMENT],
            driver_outputs: [0x1111, 0x2222, 4, 0x4444, 0x5555],
            expected_capture: [0, 1, 0, INITIAL_CX, INITIAL_DX, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "public detectgraph returns the deterministic VGA result",
            image_offset: 0x081E,
            args: vec![0x0A10, BLOCK_SEGMENT, 0x0A20, BLOCK_SEGMENT],
            driver_outputs: outputs(),
            expected_capture: [0; 6],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "visual page follows descriptor callback twelve with a byte value",
            image_offset: 0x1B4E,
            args: vec![0x12FE],
            driver_outputs: [0x1111, 0x0300, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0x32, 0x00FE, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "active page follows descriptor callback ten with a byte value",
            image_offset: 0x1B71,
            args: vec![0xAB03],
            driver_outputs: [0x1111, 0x0300, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0x32, 3, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "write mode follows descriptor callback fourteen with a byte value",
            image_offset: 0x1B97,
            args: vec![0xCD02],
            driver_outputs: [0x1111, 0x0300, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0x32, 2, INITIAL_BX, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "mode name query preserves AH and skips the length byte",
            image_offset: 0x1F76,
            args: vec![4],
            driver_outputs: [0x1111, 0x0200, 0x3333, 0x4444, BLOCK_SEGMENT],
            expected_capture: [0, 0xA102, INITIAL_BX, 4, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::Far(BLOCK_SEGMENT, 0x0201),
        },
        Case {
            name: "RGB palette update raises the component-form flag",
            image_offset: 0x1FD2,
            args: vec![0x1234, 1, 2, 3],
            driver_outputs: outputs(),
            expected_capture: [0x1A, 0x9234, 1, 2, 3, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "indexed palette update zero extends the index",
            image_offset: 0x1FF8,
            args: vec![0x12FE, 0xABCD],
            driver_outputs: outputs(),
            expected_capture: [0x1A, 0x00FE, 0xABCD, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "floodfill switches to and restores the workspace-owned stack",
            image_offset: 0x205B,
            args: vec![123, 456, 7],
            driver_outputs: outputs(),
            expected_capture: [0x2C, 123, 456, 7, 0x5400, BLOCK_SEGMENT],
            expected_return: ExpectedReturn::None,
        },
        Case {
            name: "text height measures the linked one-character sample",
            image_offset: 0x21AA,
            args: vec![],
            driver_outputs: [0x1111, 0x2222, 0x0042, 0x4444, 0x5555],
            expected_capture: [
                0x28,
                INITIAL_AX,
                0x21A8,
                1,
                INITIAL_DX,
                dos::hooks::IMAGE_SEGMENT,
            ],
            expected_return: ExpectedReturn::Word(0x0042),
        },
        Case {
            name: "public textheight delegates to the linked one-character sample",
            image_offset: 0x19FA,
            args: vec![0x0200, BLOCK_SEGMENT],
            driver_outputs: [0x1111, 0x2222, 0x0042, 0x4444, 0x5555],
            expected_capture: [
                0x28,
                0x47F3,
                0x21A8,
                1,
                INITIAL_DX,
                dos::hooks::IMAGE_SEGMENT,
            ],
            expected_return: ExpectedReturn::Word(0x0042),
        },
        Case {
            name: "getpixel returns only the driver's low colour byte",
            image_offset: 0x21CB,
            args: vec![10, 20],
            driver_outputs: [0x1111, 0x2222, 0x3333, 0xABCD, 0x5555],
            expected_capture: [0x2E, 10, 20, INITIAL_CX, INITIAL_DX, INITIAL_ES],
            expected_return: ExpectedReturn::Word(0x00CD),
        },
    ];

    let image = x86::linear(dos::hooks::IMAGE_SEGMENT, 0);
    let graphc_data = image + 0x3_FE30;
    let state = x86::linear(DRIVER_STATE_SEGMENT, 0);
    let ordinary_stub = x86::linear(DRIVER_STUB_SEGMENT, 0);
    let flood_stub = x86::linear(FLOOD_STUB_SEGMENT, 0);
    let mode_stub = x86::linear(BLOCK_SEGMENT, MODE_STUB_OFFSET);
    let mode_capture = x86::linear(BLOCK_SEGMENT, 0x0100);
    let stack_segment = machine.cpu.seg[x86::SS];
    let stack_top = machine.cpu.gpr[x86::SP].wrapping_sub(0x80);
    let mut failures = Vec::new();

    for c in cases {
        let (stub_segment, stub) = if c.image_offset == 0x205B {
            (FLOOD_STUB_SEGMENT, flood_stub)
        } else {
            (DRIVER_STUB_SEGMENT, ordinary_stub)
        };
        machine
            .mem
            .write16(image + DRIVER_BLOCK_OFFSET, DRIVER_STATE_SEGMENT);
        machine
            .mem
            .write16(state + u32::from(DRIVER_DISPATCH_OFFSET), 0);
        machine
            .mem
            .write16(state + u32::from(DRIVER_DISPATCH_OFFSET) + 2, stub_segment);
        let prefix = if c.image_offset == 0x205B {
            FLOOD_STUB_PREFIX
        } else {
            &[]
        };
        for (index, byte) in prefix.iter().chain(DRIVER_STUB.iter()).copied().enumerate() {
            machine.mem.write8(stub + index as u32, byte);
        }
        for (index, byte) in MODE_STUB.iter().copied().enumerate() {
            machine.mem.write8(mode_stub + index as u32, byte);
        }
        machine.mem.write16(mode_capture, 0);
        machine.mem.write16(mode_capture + 2, 80);
        machine.mem.write16(mode_capture + 4, 0);
        machine.mem.write16(mode_capture + 6, 0);
        machine.mem.write16(mode_capture + 8, 0);
        for offset in (0x100..=0x23E).step_by(2) {
            machine.mem.write16(stub + offset, 0);
        }
        for (index, value) in c.driver_outputs.into_iter().enumerate() {
            machine.mem.write16(stub + 0x120 + index as u32 * 2, value);
        }
        machine.mem.write8(state + 0x6F7, 2);
        machine.mem.write8(state + 0x6F6, 0x55);
        machine
            .mem
            .write8(state + 0x6F8, if c.image_offset == 0x1A69 { 5 } else { 4 });
        machine.mem.write8(state + 0x6F9, 7);
        machine.mem.write8(
            state + 0x6FF,
            if matches!(c.image_offset, 0x0FCB | 0x0FF9 | 0x1B0F) {
                0x12
            } else {
                0x55
            },
        );
        machine.mem.write8(
            state + 0x98,
            if matches!(c.image_offset, 0x0FCB | 0x0FF9 | 0x1B0F) {
                0xA5
            } else {
                0
            },
        );
        machine.mem.write16(state + 0x235, 0x0700);
        machine.mem.write16(state + 0x237, BLOCK_SEGMENT);
        machine.mem.write16(state + 0x2B4, 0);
        machine.mem.write16(state + 0x2B6, 0);
        machine.mem.write16(state + 0x6FB, 0x0600);
        machine.mem.write16(state + 0x6FD, BLOCK_SEGMENT);
        let workspace = x86::linear(BLOCK_SEGMENT, 0x0600);
        machine
            .mem
            .write8(workspace + 22, if c.image_offset == 0x1A69 { 1 } else { 0 });
        machine.mem.write16(workspace + 0x0C, 0x0800);
        machine.mem.write16(workspace + 0x0E, 0x5400);
        machine.mem.write16(workspace + 0x10, 0x0100);
        if c.image_offset == 0x1C5B {
            match c.args[2] {
                0x0A10 => {
                    machine
                        .mem
                        .write16(x86::linear(BLOCK_SEGMENT, 0x0A00), 0xCCCC);
                    machine.mem.write16(x86::linear(BLOCK_SEGMENT, 0x0A10), 0);
                    machine
                        .mem
                        .write16(x86::linear(BLOCK_SEGMENT, 0x0A20), 0xBBBB);
                }
                0x0A30 => {
                    machine.mem.write16(x86::linear(BLOCK_SEGMENT, 0x0A30), 5);
                    machine.mem.write16(x86::linear(BLOCK_SEGMENT, 0x0A40), 3);
                    machine
                        .mem
                        .write16(x86::linear(BLOCK_SEGMENT, 0x0A50), 0xCCCC);
                }
                0x0A60 => {
                    machine
                        .mem
                        .write16(x86::linear(BLOCK_SEGMENT, 0x0A60), 0xFFFF);
                    machine.mem.write16(x86::linear(BLOCK_SEGMENT, 0x0A70), 3);
                    machine
                        .mem
                        .write16(x86::linear(BLOCK_SEGMENT, 0x0A80), 0xCCCC);
                }
                _ => unreachable!("unexpected autodetect pointer"),
            }
        }
        if matches!(c.image_offset, 0x081E | 0x1CC2) {
            machine
                .mem
                .write16(x86::linear(BLOCK_SEGMENT, 0x0A10), 0xAAAA);
            machine
                .mem
                .write16(x86::linear(BLOCK_SEGMENT, 0x0A20), 0xBBBB);
        }
        if c.image_offset == 0x1ED9 {
            let source = x86::linear(BLOCK_SEGMENT, 0x0300);
            for (index, value) in [11, 22, 33, 44, 55, 66].into_iter().enumerate() {
                machine.mem.write16(source + index as u32 * 2, value);
            }
        }
        if matches!(
            c.image_offset,
            0x0A39 | 0x0F28 | 0x168B | 0x1C0A | 0x1B4E | 0x1B71 | 0x1B97
        ) {
            let descriptor = x86::linear(BLOCK_SEGMENT, 0x0300);
            machine.mem.write16(descriptor + 8, MODE_STUB_OFFSET);
            machine.mem.write16(descriptor + 10, MODE_STUB_OFFSET);
            machine.mem.write16(descriptor + 12, MODE_STUB_OFFSET);
            machine.mem.write16(descriptor + 14, MODE_STUB_OFFSET);
        }
        if c.image_offset == 0x0A39 {
            machine.mem.write16(graphc_data + 0x2C1, 3);
            machine.mem.write16(graphc_data + 0x292, 0x0400);
            machine.mem.write16(graphc_data + 0x0402, 639);
            machine.mem.write16(graphc_data + 0x0404, 479);
            machine.mem.write8(graphc_data + 0x2C3, 0x5A);
            let palette = x86::linear(BLOCK_SEGMENT, 0x0300);
            for (index, byte) in [16, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
                .into_iter()
                .enumerate()
            {
                machine.mem.write8(palette + index as u32, byte);
            }
            // The descriptor callback field deliberately shares the returned
            // palette block; the original copies those exact overwritten
            // bytes before later using the block as a descriptor.
            machine.mem.write16(palette + 14, MODE_STUB_OFFSET);
            machine.mem.write16(state + 0x2B4, 0x0400);
            machine.mem.write16(state + 0x2B6, BLOCK_SEGMENT);
            let font = x86::linear(BLOCK_SEGMENT, 0x0400);
            machine.mem.write8(font + 1, 3);
            machine.mem.write16(font + 0x10, 0x0806);
            for offset in 0x2B8..=0x2FC {
                machine.mem.write8(graphc_data + offset, 0xCC);
            }
        }
        if c.image_offset == 0x0F28 {
            let registry = if c.name.contains("registry transition") {
                2
            } else {
                3
            };
            machine.mem.write16(graphc_data + 0x2C1, registry);
            machine.mem.write16(graphc_data + 0x2AC, 7);
            machine.mem.write16(graphc_data + 0x2AE, 0xAAAA);
            machine.mem.write16(graphc_data + 0x2B4, 0x0800);
            machine.mem.write16(graphc_data + 0x2B6, BLOCK_SEGMENT);
            let source = x86::linear(BLOCK_SEGMENT, 0x0800);
            for index in 0..19 {
                machine.mem.write8(source + index, 0);
            }
            machine.mem.write8(source + 1, 3);
            machine.mem.write16(source + 2, 639);
            machine.mem.write16(source + 4, 479);
            machine.mem.write16(source + 14, 7_500);
            let active_image = if c.name.contains("rotates") {
                [0x0900, BLOCK_SEGMENT]
            } else {
                [0, 0]
            };
            machine.mem.write16(graphc_data + 0x29A, active_image[0]);
            machine.mem.write16(graphc_data + 0x29C, active_image[1]);
            machine.mem.write16(graphc_data + 0x231, 0x0A00);
            machine.mem.write16(graphc_data + 0x233, BLOCK_SEGMENT);

            let palette = x86::linear(BLOCK_SEGMENT, 0x0300);
            for (index, byte) in [16, 3, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
                .into_iter()
                .enumerate()
            {
                machine.mem.write8(palette + index as u32, byte);
            }
            machine.mem.write16(palette + 14, MODE_STUB_OFFSET);
            machine.mem.write16(palette + 0x10, 0x0806);
        }
        if c.image_offset == 0x0B29 {
            machine
                .mem
                .write16(x86::linear(BLOCK_SEGMENT, 0x0A10), 0xFFFF);
            machine.mem.write16(x86::linear(BLOCK_SEGMENT, 0x0A20), 3);
            machine.mem.write16(graphc_data + 0x94, 0x0123);
            machine.mem.write16(graphc_data + 0x96, 0x4567);
            machine.mem.write16(graphc_data + 0x2AE, 0xAAAA);
            machine.mem.write16(graphc_data + 0x2C1, 3);
            machine.mem.write8(graphc_data + 0x291, 3);
        }
        if c.image_offset == 0x0FF9 {
            let active = !c.name.contains("inactive");
            machine.mem.write8(graphc_data + 0x291, u8::from(active));
            machine.mem.write16(graphc_data + 0x2C1, 3);
            machine.mem.write16(graphc_data + 0x2AE, 0xAAAA);
            machine.mem.write16(graphc_data + 0x2A4, 0);
            machine.mem.write16(graphc_data + 0x2A6, 0);
            machine.mem.write16(graphc_data + 0x29E, 0);
            machine.mem.write16(graphc_data + 0x2A0, 0);
            machine.mem.write16(graphc_data + 0x29A, 0x0900);
            machine.mem.write16(graphc_data + 0x29C, BLOCK_SEGMENT);
            for index in 0..20u32 {
                machine.mem.write16(graphc_data + 0x105 + index * 15 + 8, 0);
            }
        }
        if c.image_offset == 0x17EC {
            machine.mem.write16(graphc_data + 0x292, 0x0400);
            machine.mem.write8(
                graphc_data + 0x0401,
                if c.name.contains("raster driver") {
                    3
                } else {
                    1
                },
            );
            machine.mem.write16(graphc_data + 0x103, 10);
            machine.mem.write16(
                graphc_data + 0x2F4,
                if c.name.contains("already-current") {
                    2
                } else {
                    1
                },
            );
            machine.mem.write16(
                graphc_data + 0x2C5,
                if c.name.contains("already-loaded") {
                    2
                } else {
                    1
                },
            );
            machine.mem.write16(graphc_data + 0x2AE, 0xAAAA);
            for index in 0..10u32 {
                let entry = graphc_data + 0x105 + index * 15;
                machine.mem.write16(entry, 0);
                machine.mem.write16(entry + 2, 0);
                machine.mem.write16(entry + 4, 0);
                machine.mem.write16(entry + 6, 0);
                machine.mem.write16(entry + 8, 0);
            }
            if c.name.contains("already-loaded") {
                let entry = graphc_data + 0x105 + 15;
                machine.mem.write16(entry + 4, 0x0500);
                machine.mem.write16(entry + 6, BLOCK_SEGMENT);
            }
            if c.name.contains("resident registered") {
                let entry = graphc_data + 0x105 + 30;
                machine.mem.write16(entry + 4, 0x0520);
                machine.mem.write16(entry + 6, BLOCK_SEGMENT);
            }
            let font = x86::linear(BLOCK_SEGMENT, 0x0400);
            machine.mem.write8(font + 1, 3);
            machine.mem.write16(font + 0x10, 0x0806);
            machine.mem.write16(state + 0x2B4, 0x0400);
            machine.mem.write16(state + 0x2B6, BLOCK_SEGMENT);
        }
        if matches!(c.image_offset, 0x11EB | 0x1285 | 0x12AA) {
            machine.mem.write16(graphc_data + 0x2BD, 100);
            machine.mem.write16(graphc_data + 0x2BF, 200);
        }
        if c.image_offset == 0x1151 {
            machine.mem.write16(graphc_data + 0x2C7, 10);
            machine.mem.write16(graphc_data + 0x2C9, 20);
            machine.mem.write16(graphc_data + 0x2CB, 110);
            machine.mem.write16(graphc_data + 0x2CD, 220);
            let pattern = if c.name.contains("caller-supplied") {
                12
            } else {
                3
            };
            machine.mem.write16(graphc_data + 0x2D7, pattern);
            machine.mem.write16(graphc_data + 0x2D9, 7);
            for (index, byte) in [0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81]
                .into_iter()
                .enumerate()
            {
                machine.mem.write8(graphc_data + 0x2DB + index as u32, byte);
            }
            machine.mem.write16(graphc_data + 0x2BD, 100);
            machine.mem.write16(graphc_data + 0x2BF, 200);
        }
        if matches!(c.image_offset, 0x147D | 0x14A7 | 0x1508) {
            machine.mem.write16(graphc_data + 0x2A8, 10_000);
            machine.mem.write16(graphc_data + 0x2AA, 7_500);
        }
        if c.image_offset == 0x0FCB {
            let active = if c.name.contains("nonnull") {
                [0x0800, BLOCK_SEGMENT]
            } else {
                [0, 0]
            };
            machine.mem.write16(graphc_data + 0x29A, active[0]);
            machine.mem.write16(graphc_data + 0x29C, active[1]);
            machine.mem.write16(graphc_data + 0x231, 0x0900);
            machine.mem.write16(graphc_data + 0x233, BLOCK_SEGMENT);
        }
        if c.image_offset == 0x1261 {
            let source = x86::linear(BLOCK_SEGMENT, 0x0200);
            let value: &[u8] = if c.args[0] == 0 {
                &[0, 0]
            } else {
                &[4, b'M', b'O', b'D', b'E', 0]
            };
            for (index, byte) in value.iter().copied().enumerate() {
                machine.mem.write8(source + index as u32, byte);
            }
            for index in 0..8 {
                machine.mem.write8(graphc_data + 0x479 + index, 0xCC);
            }
        }
        if c.image_offset == 0x162A {
            let registry = if c.name.contains("registry is inactive") {
                0
            } else {
                3
            };
            machine.mem.write16(graphc_data + 0x2C1, registry);
            machine.mem.write8(graphc_data + 0x2E3, 16);
            for index in 0..=16 {
                machine.mem.write8(graphc_data + 0x2E4 + index, 0xAA);
            }
            machine.mem.write8(graphc_data + 0x2BA, 0x55);
        }

        machine.cpu.seg[x86::CS] = dos::hooks::IMAGE_SEGMENT;
        machine.cpu.seg[x86::DS] = 0x6000;
        machine.cpu.seg[x86::SS] = stack_segment;
        machine.cpu.seg[x86::ES] = INITIAL_ES;
        machine.cpu.ip = c.image_offset as u16;
        machine.cpu.gpr[x86::SP] = stack_top;
        machine.cpu.gpr[x86::AX] = INITIAL_AX;
        machine.cpu.gpr[x86::BX] = INITIAL_BX;
        machine.cpu.gpr[x86::CX] = INITIAL_CX;
        machine.cpu.gpr[x86::DX] = INITIAL_DX;
        machine.cpu.gpr[x86::BP] = 0x369C;
        machine.cpu.gpr[x86::SI] = 0x1357;
        machine.cpu.gpr[x86::DI] = 0x2468;

        let stack = x86::linear(stack_segment, stack_top);
        machine.mem.write16(stack, 0x0008);
        machine.mem.write16(stack + 2, 0x7000);
        for (index, value) in c.args.iter().copied().enumerate() {
            machine.mem.write16(stack + 4 + index as u32 * 2, value);
        }

        let hook = machine
            .hook_here()
            .unwrap_or_else(|| panic!("hook not installed for {}", c.name));
        let comparison = machine.shadow_call(&hook);
        let expected_calls = match c.image_offset {
            0x1285 | 0x12AA | 0x147D | 0x14A7 | 0x1508 | 0x1DFB | 0x1E3C | 0x1EA9 => 2,
            0x1E6C => 3,
            0x1AD9 => 2,
            0x1151 if c.name.contains("caller-supplied") => 7,
            0x1151 => 6,
            0x0A39 => 20,
            0x0F28
                if c.name.contains("registry transition") || c.name.contains("rejects a mode") =>
            {
                0
            }
            0x0F28 => 22,
            0x0FF9 if c.name.contains("inactive") => 0,
            0x0FF9 => 1,
            0x081E | 0x0B29 | 0x1C5B | 0x1CC2 => 0,
            0x162A if c.name.contains("rejects") => 0,
            _ => 1,
        };
        // The operation-history recorder adds five synthetic instructions
        // per driver call. Keep function costs in the same terms as the
        // established one-record oracle rather than pricing the new test
        // instrumentation as game code.
        let original_instructions = comparison
            .original_instructions
            .saturating_sub(expected_calls * 5);
        if let Some(expected_cost) = match c.image_offset {
            0x0A39 => Some(1_279),
            0x0B29 => Some(101),
            0x0F28 if c.name.contains("registry transition") => Some(13),
            0x0F28 if c.name.contains("rejects a mode") => Some(17),
            0x0F28 if c.name.contains("rotates") => Some(1_429),
            0x0F28 => Some(1_424),
            0x0FF9 if c.name.contains("inactive") => Some(13),
            0x0FF9 => Some(251),
            0x17EC if c.name.contains("default font") => Some(75),
            0x17EC if c.name.contains("raster driver") => Some(76),
            0x17EC if c.name.contains("invalid font") => Some(80),
            0x17EC if c.name.contains("already-current") => Some(84),
            0x17EC if c.name.contains("already-loaded") => Some(96),
            0x17EC if c.name.contains("resident registered") => Some(107),
            0x11EB => Some(67),
            0x1285 => Some(100),
            0x12AA => Some(108),
            0x147D | 0x1508 => Some(466),
            0x14A7 => Some(468),
            0x0FCB => Some(if c.name.contains("nonnull") { 44 } else { 49 }),
            0x1261 => Some(if c.args[0] == 0 { 72 } else { 88 }),
            0x162A => Some(if c.name.contains("registry is inactive") {
                13
            } else if c.name.contains("index beyond") {
                18
            } else if c.name.contains("negative colour") {
                20
            } else if c.args[0] == 0 {
                63
            } else {
                62
            }),
            0x1151 => Some(if c.name.contains("caller-supplied") {
                327
            } else {
                279
            }),
            _ => None,
        } {
            assert_eq!(
                original_instructions, expected_cost,
                "{} instruction cost",
                c.name
            );
        }
        if matches!(c.image_offset, 0x1C5B | 0x1CC2) {
            let expected_cost = if c.image_offset == 0x1CC2 {
                97
            } else {
                match c.args[2] {
                    0x0A10 => 110,
                    0x0A30 => 34,
                    0x0A60 => 26,
                    _ => unreachable!("unexpected autodetect pointer"),
                }
            };
            assert_eq!(
                original_instructions, expected_cost,
                "{} instruction cost",
                c.name
            );
        }
        if !comparison.agreed() {
            let captured = [
                machine.mem.read16(stub + 0x102),
                machine.mem.read16(stub + 0x104),
                machine.mem.read16(stub + 0x106),
                machine.mem.read16(stub + 0x108),
                machine.mem.read16(stub + 0x10A),
                machine.mem.read16(stub + 0x10C),
                machine.mem.read16(stub + 0x10E),
                machine.mem.read16(stub + 0x110),
            ];
            failures.push(format!(
                "{}: {}; committed capture {captured:04X?}",
                c.name,
                comparison.differences.join("; ")
            ));
            continue;
        }

        assert_eq!(
            machine.mem.read16(stub + 0x100),
            expected_calls as u16,
            "{} call count",
            c.name
        );
        let captured = [
            machine.mem.read16(stub + 0x102),
            machine.mem.read16(stub + 0x104),
            machine.mem.read16(stub + 0x106),
            machine.mem.read16(stub + 0x108),
            machine.mem.read16(stub + 0x10A),
            machine.mem.read16(stub + 0x10C),
        ];
        assert_eq!(captured, c.expected_capture, "{} driver request", c.name);
        if c.image_offset == 0x1ED9 {
            let destination = x86::linear(BLOCK_SEGMENT, 0x0400);
            let copied =
                std::array::from_fn(|index| machine.mem.read16(destination + index as u32 * 2));
            assert_eq!(copied, [11, 22, 33, 44, 55, 66], "{} copy", c.name);
        }
        if matches!(
            c.image_offset,
            0x0A39 | 0x0F28 | 0x168B | 0x1C0A | 0x1B4E | 0x1B71 | 0x1B97
        ) {
            if c.image_offset == 0x0F28
                && (c.name.contains("registry transition") || c.name.contains("rejects a mode"))
            {
                assert_eq!(machine.mem.read16(mode_capture), 0, "{}", c.name);
                continue;
            }
            assert_eq!(
                machine.mem.read16(mode_capture),
                1,
                "{} mode callback count",
                c.name
            );
            let callback_value = if matches!(c.image_offset, 0x168B | 0x1C0A) {
                c.driver_outputs[0]
            } else if c.image_offset == 0x0A39 {
                0
            } else if c.image_offset == 0x0F28 {
                0
            } else {
                c.args[0] & 0x00FF
            };
            assert_eq!(
                machine.mem.read16(mode_capture + 4),
                callback_value,
                "{} mode callback AX",
                c.name
            );
            assert_eq!(
                machine.mem.read16(mode_capture + 6),
                0x32,
                "{} mode callback SI",
                c.name
            );
        }
        if c.image_offset == 0x0A39 {
            let operations: Vec<u16> = (0..20)
                .map(|index| machine.mem.read16(stub + 0x140 + index * 2))
                .collect();
            assert_eq!(
                operations,
                [
                    0x38, 8, 0x3A, 0x1C, 0x3A, 0x1A, 0x3A, 0x1E, 0x3A, 0x3A, 0x1E, 0x20, 0x3A,
                    0x1E, 0x20, 0x22, 0x24, 0x2A, 0x32, 8,
                ],
                "{} operation order",
                c.name
            );
            assert_eq!(
                [
                    machine.mem.read16(graphc_data + 0x2C7),
                    machine.mem.read16(graphc_data + 0x2C9),
                    machine.mem.read16(graphc_data + 0x2CB),
                    machine.mem.read16(graphc_data + 0x2CD),
                    machine.mem.read16(graphc_data + 0x2CF),
                ],
                [0, 0, 639, 479, 1],
                "{} viewport",
                c.name
            );
            assert_eq!(
                [
                    machine.mem.read16(graphc_data + 0x2D1),
                    machine.mem.read16(graphc_data + 0x2D3),
                    machine.mem.read16(graphc_data + 0x2D5),
                    machine.mem.read16(graphc_data + 0x2D7),
                    machine.mem.read16(graphc_data + 0x2D9),
                ],
                [0, 0, 1, 1, 15],
                "{} line and fill settings",
                c.name
            );
            assert_eq!(
                [
                    machine.mem.read16(graphc_data + 0x2F4),
                    machine.mem.read16(graphc_data + 0x2F6),
                    machine.mem.read16(graphc_data + 0x2F8),
                    machine.mem.read16(graphc_data + 0x2FA),
                    machine.mem.read16(graphc_data + 0x2FC),
                ],
                [0, 0, 1, 0, 2],
                "{} text settings",
                c.name
            );
            assert_eq!(
                [
                    machine.mem.read16(graphc_data + 0x2BD),
                    machine.mem.read16(graphc_data + 0x2BF),
                ],
                [0, 0],
                "{} current point",
                c.name
            );
        }
        if c.image_offset == 0x0F28 {
            let operations: Vec<u16> = (0..22)
                .map(|index| machine.mem.read16(stub + 0x140 + index * 2))
                .collect();
            let mut expected = vec![0, 2];
            expected.extend([
                0x38, 8, 0x3A, 0x1C, 0x3A, 0x1A, 0x3A, 0x1E, 0x3A, 0x3A, 0x1E, 0x20, 0x3A, 0x1E,
                0x20, 0x22, 0x24, 0x2A, 0x32, 8,
            ]);
            assert_eq!(operations, expected, "{} operation order", c.name);
            assert_eq!(
                [
                    machine.mem.read16(graphc_data + 0x292),
                    machine.mem.read16(graphc_data + 0x294),
                    machine.mem.read16(graphc_data + 0x298),
                    machine.mem.read16(graphc_data + 0x2A8),
                    machine.mem.read16(graphc_data + 0x2AA),
                ],
                [0x239, 0x24C, 4, 7_500, 10_000],
                "{} installed state",
                c.name
            );
            let expected_images = if c.name.contains("rotates") {
                [0, 0, 0x0900, BLOCK_SEGMENT]
            } else {
                [0, 0, 0x0A00, BLOCK_SEGMENT]
            };
            assert_eq!(
                [
                    machine.mem.read16(graphc_data + 0x29A),
                    machine.mem.read16(graphc_data + 0x29C),
                    machine.mem.read16(graphc_data + 0x231),
                    machine.mem.read16(graphc_data + 0x233),
                ],
                expected_images,
                "{} driver images",
                c.name
            );
        }
        if matches!(c.image_offset, 0x1A64 | 0x1A69) {
            assert_eq!(
                (
                    machine.mem.read16(state + 0x2B6),
                    machine.mem.read16(state + 0x2B4)
                ),
                (c.driver_outputs[4], c.driver_outputs[1]),
                "{} stored driver state",
                c.name
            );
        }
        if c.image_offset == 0x1A64 {
            assert_eq!(
                machine.mem.read8(x86::linear(0x6000, 0x06FF)),
                0xFF,
                "{} saved video marker",
                c.name
            );
        }
        if c.image_offset == 0x1CFF {
            assert_eq!(
                (
                    machine.mem.read16(state + 0x6FD),
                    machine.mem.read16(state + 0x6FB)
                ),
                (BLOCK_SEGMENT, 0x0600),
                "{} retained workspace",
                c.name
            );
        }
        if c.image_offset == 0x1AD9 {
            assert_eq!(machine.mem.read8(state + 0x6F7), 4, "{} graph mode", c.name);
        }
        if matches!(c.image_offset, 0x0FCB | 0x1B0F) {
            assert_eq!(
                machine.mem.read8(state + 0x6FF),
                0xFF,
                "{} cleared saved mode",
                c.name
            );
        }
        if c.image_offset == 0x0FF9 {
            if c.name.contains("inactive") {
                assert_eq!(
                    machine.mem.read16(graphc_data + 0x2AE),
                    u16::MAX,
                    "{} error",
                    c.name
                );
            } else {
                assert_eq!(
                    [
                        u16::from(machine.mem.read8(graphc_data + 0x291)),
                        machine.mem.read16(graphc_data + 0x2C1),
                        machine.mem.read16(graphc_data + 0x2A8),
                        machine.mem.read16(graphc_data + 0x2AA),
                        machine.mem.read16(graphc_data + 0x29A),
                        machine.mem.read16(graphc_data + 0x29C),
                    ],
                    [0, 0, 1, 1, 0, 0],
                    "{} cleared state",
                    c.name
                );
            }
        }
        if c.image_offset == 0x0FCB {
            let expected = if c.name.contains("nonnull") {
                [0x0800, BLOCK_SEGMENT, 0x0900, BLOCK_SEGMENT]
            } else {
                [0x0900, BLOCK_SEGMENT, 0x04E3, dos::hooks::IMAGE_SEGMENT]
            };
            assert_eq!(
                [
                    machine.mem.read16(graphc_data + 0x29A),
                    machine.mem.read16(graphc_data + 0x29C),
                    machine.mem.read16(graphc_data + 0x231),
                    machine.mem.read16(graphc_data + 0x233),
                ],
                expected,
                "{} driver-image rotation",
                c.name
            );
        }
        if c.image_offset == 0x1261 {
            let copied: [u8; 8] =
                std::array::from_fn(|index| machine.mem.read8(graphc_data + 0x479 + index as u32));
            let expected = if c.args[0] == 0 {
                *b"\0\xCC\xCC\xCC\xCC\xCC\xCC\xCC"
            } else {
                *b"MODE\0\xCC\xCC\xCC"
            };
            assert_eq!(copied, expected, "{} copied mode name", c.name);
        }
        if c.image_offset == 0x162A {
            let rejected = c.name.contains("rejects");
            let expected_entry = if rejected { 0xAA } else { c.args[1] as u8 };
            assert_eq!(
                machine
                    .mem
                    .read8(graphc_data + 0x2E4 + u32::from(c.args[0])),
                expected_entry,
                "{} shadow palette",
                c.name
            );
            let expected_background = if !rejected && c.args[0] == 0 { 0 } else { 0x55 };
            assert_eq!(
                machine.mem.read8(graphc_data + 0x2BA),
                expected_background,
                "{} shadow background",
                c.name
            );
        }
        if c.image_offset == 0x1C5B {
            let (current, driver, mode, expected) = match c.args[2] {
                0x0A10 => (0x0A00, 0x0A10, 0x0A20, [1, 9, 2]),
                0x0A30 => (0x0A50, 0x0A30, 0x0A40, [1, 5, 3]),
                0x0A60 => (0x0A80, 0x0A60, 0x0A70, [0xCCCC, 0xFFFF, 3]),
                _ => unreachable!("unexpected autodetect pointer"),
            };
            assert_eq!(
                [
                    machine.mem.read16(x86::linear(BLOCK_SEGMENT, current)),
                    machine.mem.read16(x86::linear(BLOCK_SEGMENT, driver)),
                    machine.mem.read16(x86::linear(BLOCK_SEGMENT, mode)),
                ],
                expected,
                "{} detection results",
                c.name
            );
        }
        if matches!(c.image_offset, 0x081E | 0x1CC2) {
            assert_eq!(
                [
                    machine.mem.read16(x86::linear(BLOCK_SEGMENT, 0x0A10)),
                    machine.mem.read16(x86::linear(BLOCK_SEGMENT, 0x0A20)),
                ],
                [9, 2],
                "{} detection results",
                c.name
            );
            assert_eq!(
                machine.mem.read8(state + 0x6F6),
                0x55,
                "{} preserved internal driver",
                c.name
            );
        }
        if c.image_offset == 0x077F {
            assert_eq!(
                [
                    machine.mem.read16(x86::linear(BLOCK_SEGMENT, 0x0A00)),
                    machine.mem.read16(x86::linear(BLOCK_SEGMENT, 0x0A10)),
                ],
                [0, 3],
                "{} mode range",
                c.name
            );
        }
        if matches!(c.image_offset, 0x11EB | 0x1285 | 0x12AA) {
            let expected = if c.image_offset == 0x1285 {
                [300, 400]
            } else {
                [105, 190]
            };
            assert_eq!(
                [
                    machine.mem.read16(graphc_data + 0x2BD),
                    machine.mem.read16(graphc_data + 0x2BF),
                ],
                expected,
                "{} remembered point",
                c.name
            );
        }
        if c.image_offset == 0x1151 {
            let expected_pattern = if c.name.contains("caller-supplied") {
                12
            } else {
                3
            };
            assert_eq!(
                [
                    machine.mem.read16(graphc_data + 0x2D7),
                    machine.mem.read16(graphc_data + 0x2D9),
                    machine.mem.read16(graphc_data + 0x2BD),
                    machine.mem.read16(graphc_data + 0x2BF),
                ],
                [expected_pattern, 7, 0, 0],
                "{} restored fill and point",
                c.name
            );
        }
        if c.image_offset == 0x205B {
            let alternate_top = 0x0800u16 + 0x0100 - 2;
            assert_eq!(
                machine.mem.read16(stub + 0x10E),
                0x5400,
                "{} callback SS",
                c.name
            );
            assert_eq!(
                machine.mem.read16(stub + 0x110),
                alternate_top.wrapping_sub(8),
                "{} callback SP",
                c.name
            );
            let alternate = x86::linear(0x5400, alternate_top.wrapping_sub(8));
            assert_eq!(
                [
                    machine.mem.read16(alternate),
                    machine.mem.read16(alternate + 2),
                    machine.mem.read16(alternate + 4),
                    machine.mem.read16(alternate + 6),
                ],
                [
                    0x2093,
                    dos::hooks::IMAGE_SEGMENT,
                    stack_segment,
                    stack_top.wrapping_sub(8),
                ],
                "{} abandoned alternate-stack frame",
                c.name
            );
        }
        match c.expected_return {
            ExpectedReturn::None => {}
            ExpectedReturn::Word(value) => {
                assert_eq!(machine.cpu.gpr[x86::AX], value, "{} return", c.name);
            }
            ExpectedReturn::Far(segment, offset) => {
                assert_eq!(
                    (machine.cpu.gpr[x86::DX], machine.cpu.gpr[x86::AX]),
                    (segment, offset),
                    "{} far return",
                    c.name
                );
            }
        }
    }

    assert!(
        failures.is_empty(),
        "GRAPH public wrappers diverged:\n  {}",
        failures.join("\n  ")
    );
}
