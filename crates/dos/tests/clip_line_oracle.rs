//! Generated-input comparison for BGIOVR's native line clipper.
//!
//! The gameplay shadow test proves the paths a recorded session reaches. This
//! test enters the linked routine directly with boundary, rejection, swap and
//! signed-overflow cases so those less common paths are not left to chance.

use std::path::PathBuf;

use port::display::{clip_line, clip_rectangle, ClipPoint, ClipRectangle};

const DRIVER_IMAGE_OFFSET: u16 = 0x2450;
const CLIP_LINE_OFFSET: u16 = 0x115C;
const CLIP_RECTANGLE_OFFSET: u16 = 0x1310;

const CLIP_STATE: u16 = 0x83;
const CLIP_LEFT: u16 = 0x88;
const CLIP_TOP: u16 = 0x8A;
const CLIP_RIGHT: u16 = 0x8C;
const CLIP_BOTTOM: u16 = 0x8E;
const CLIPPING_OFF: u16 = 0x92;
const DELTA_X: u16 = 0x1150;
const DELTA_Y: u16 = 0x1152;
const CURRENT_X: u16 = 0x1154;
const CURRENT_Y: u16 = 0x1156;
const OTHER_X: u16 = 0x1158;
const OTHER_Y: u16 = 0x115A;

fn game_root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik")
}

#[derive(Clone, Copy, Debug)]
struct Case {
    name: &'static str,
    first: ClipPoint,
    second: ClipPoint,
    clip: ClipRectangle,
    clipping_off: bool,
}

#[test]
fn native_clipper_matches_the_linked_overlay_on_generated_paths() {
    let root = game_root();
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    let screen = ClipRectangle {
        left: 0,
        top: 0,
        right: 639,
        bottom: 479,
    };
    let cases = [
        Case {
            name: "clipping disabled",
            first: ClipPoint {
                x: 0x8000,
                y: 0xFFFF,
            },
            second: ClipPoint {
                x: 0x7FFF,
                y: 0x8000,
            },
            clip: screen,
            clipping_off: true,
        },
        Case {
            name: "both inside",
            first: ClipPoint { x: 0, y: 0 },
            second: ClipPoint { x: 639, y: 479 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "horizontal crossing",
            first: ClipPoint { x: 0xFFF6, y: 200 },
            second: ClipPoint { x: 650, y: 200 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "vertical crossing",
            first: ClipPoint { x: 300, y: 0xFFF6 },
            second: ClipPoint { x: 300, y: 500 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "second endpoint clipped through swap",
            first: ClipPoint { x: 100, y: 100 },
            second: ClipPoint { x: 700, y: 400 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "diagonal through left and bottom",
            first: ClipPoint { x: 0xFFF6, y: 100 },
            second: ClipPoint { x: 500, y: 600 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "diagonal through top and right",
            first: ClipPoint { x: 100, y: 0xFFF6 },
            second: ClipPoint { x: 700, y: 400 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "shared left outcode",
            first: ClipPoint { x: 0xFFF6, y: 100 },
            second: ClipPoint { x: 0xFFEC, y: 400 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "shared bottom outcode",
            first: ClipPoint { x: 100, y: 500 },
            second: ClipPoint { x: 400, y: 600 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "horizontal delta overflows",
            first: ClipPoint { x: 0x8000, y: 10 },
            second: ClipPoint { x: 0x7FFF, y: 20 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "vertical delta overflows after horizontal store",
            first: ClipPoint {
                x: 0xFFF6,
                y: 0x8000,
            },
            second: ClipPoint { x: 650, y: 0x7FFF },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "offset viewport rectangle",
            first: ClipPoint { x: 50, y: 75 },
            second: ClipPoint { x: 500, y: 350 },
            clip: ClipRectangle {
                left: 100,
                top: 100,
                right: 400,
                bottom: 300,
            },
            clipping_off: false,
        },
    ];

    let driver_segment = dos::hooks::IMAGE_SEGMENT + DRIVER_IMAGE_OFFSET / 16;
    let data = x86::linear(driver_segment, 0);
    let stack_segment = machine.cpu.seg[x86::SS];
    let stack_top = machine.cpu.gpr[x86::SP].wrapping_sub(0x40);

    for case in cases {
        let expected = clip_line(case.first, case.second, case.clip, case.clipping_off);

        machine.cpu.seg[x86::CS] = driver_segment;
        machine.cpu.seg[x86::DS] = driver_segment;
        machine.cpu.seg[x86::SS] = stack_segment;
        machine.cpu.ip = CLIP_LINE_OFFSET;
        machine.cpu.gpr[x86::SP] = stack_top;
        machine.cpu.gpr[x86::AX] = case.first.x;
        machine.cpu.gpr[x86::BX] = case.first.y;
        machine.cpu.gpr[x86::CX] = case.second.x;
        machine.cpu.gpr[x86::DX] = case.second.y;
        machine.cpu.gpr[x86::SI] = 0x1357;
        machine.cpu.gpr[x86::DI] = 0x2468;
        machine.cpu.gpr[x86::BP] = 0x369C;
        machine
            .mem
            .write16(x86::linear(stack_segment, stack_top), 0x7000);

        machine.mem.write8(data + u32::from(CLIP_STATE), 0xA5);
        machine
            .mem
            .write16(data + u32::from(CLIP_LEFT), case.clip.left);
        machine
            .mem
            .write16(data + u32::from(CLIP_TOP), case.clip.top);
        machine
            .mem
            .write16(data + u32::from(CLIP_RIGHT), case.clip.right);
        machine
            .mem
            .write16(data + u32::from(CLIP_BOTTOM), case.clip.bottom);
        machine
            .mem
            .write8(data + u32::from(CLIPPING_OFF), u8::from(case.clipping_off));
        for offset in [DELTA_X, DELTA_Y, CURRENT_X, CURRENT_Y, OTHER_X, OTHER_Y] {
            machine
                .mem
                .write16(data + u32::from(offset), 0xA55A ^ offset);
        }

        let hook = machine
            .hook_here()
            .unwrap_or_else(|| panic!("clip hook not installed for {}", case.name));
        let comparison = machine.shadow_call(&hook);
        assert!(
            comparison.agreed(),
            "{} diverged: {}",
            case.name,
            comparison.differences.join("; ")
        );
        assert_eq!(
            comparison.original_instructions, expected.instructions,
            "{} instruction count",
            case.name
        );
    }
}

#[test]
fn native_rectangle_gate_matches_the_linked_overlay_on_generated_paths() {
    let root = game_root();
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    let screen = ClipRectangle {
        left: 0,
        top: 0,
        right: 639,
        bottom: 479,
    };
    let cases = [
        Case {
            name: "rectangle clipping disabled",
            first: ClipPoint {
                x: 0xFFF6,
                y: 0xFFF6,
            },
            second: ClipPoint { x: 700, y: 600 },
            clip: screen,
            clipping_off: true,
        },
        Case {
            name: "rectangle wholly inside",
            first: ClipPoint { x: 10, y: 20 },
            second: ClipPoint { x: 600, y: 400 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "rectangle crossing horizontal bounds",
            first: ClipPoint { x: 0xFFF6, y: 100 },
            second: ClipPoint { x: 650, y: 400 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "rectangle crossing vertical bounds",
            first: ClipPoint { x: 100, y: 0xFFF6 },
            second: ClipPoint { x: 500, y: 600 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "rectangle rejected with original registers restored",
            first: ClipPoint { x: 0xFFF6, y: 100 },
            second: ClipPoint { x: 0xFFEC, y: 400 },
            clip: screen,
            clipping_off: false,
        },
        Case {
            name: "rectangle odd retry accepts all-ones endpoints",
            first: ClipPoint { x: 0xFF38, y: 10 },
            second: ClipPoint { x: 0xFF24, y: 20 },
            clip: ClipRectangle {
                left: 0xFF9C,
                top: 0xFF9C,
                right: 0xFFFF,
                bottom: 0xFFFF,
            },
            clipping_off: false,
        },
    ];

    let driver_segment = dos::hooks::IMAGE_SEGMENT + DRIVER_IMAGE_OFFSET / 16;
    let data = x86::linear(driver_segment, 0);
    let stack_segment = machine.cpu.seg[x86::SS];
    let stack_top = machine.cpu.gpr[x86::SP].wrapping_sub(0x40);

    for case in cases {
        let expected = clip_rectangle(case.first, case.second, case.clip, case.clipping_off);

        machine.cpu.seg[x86::CS] = driver_segment;
        machine.cpu.seg[x86::DS] = driver_segment;
        machine.cpu.seg[x86::SS] = stack_segment;
        machine.cpu.ip = CLIP_RECTANGLE_OFFSET;
        machine.cpu.gpr[x86::SP] = stack_top;
        machine.cpu.gpr[x86::AX] = case.first.x;
        machine.cpu.gpr[x86::BX] = case.first.y;
        machine.cpu.gpr[x86::CX] = case.second.x;
        machine.cpu.gpr[x86::DX] = case.second.y;
        machine.cpu.gpr[x86::SI] = 0x1357;
        machine.cpu.gpr[x86::DI] = 0x2468;
        machine.cpu.gpr[x86::BP] = 0x369C;
        machine
            .mem
            .write16(x86::linear(stack_segment, stack_top), 0x7000);

        machine.mem.write8(data + u32::from(CLIP_STATE), 0xA5);
        machine
            .mem
            .write16(data + u32::from(CLIP_LEFT), case.clip.left);
        machine
            .mem
            .write16(data + u32::from(CLIP_TOP), case.clip.top);
        machine
            .mem
            .write16(data + u32::from(CLIP_RIGHT), case.clip.right);
        machine
            .mem
            .write16(data + u32::from(CLIP_BOTTOM), case.clip.bottom);
        machine
            .mem
            .write8(data + u32::from(CLIPPING_OFF), u8::from(case.clipping_off));
        for offset in [DELTA_X, DELTA_Y, CURRENT_X, CURRENT_Y, OTHER_X, OTHER_Y] {
            machine
                .mem
                .write16(data + u32::from(offset), 0xA55A ^ offset);
        }

        let hook = machine
            .hook_here()
            .unwrap_or_else(|| panic!("rectangle hook not installed for {}", case.name));
        let comparison = machine.shadow_call(&hook);
        assert!(
            comparison.agreed(),
            "{} diverged: {}",
            case.name,
            comparison.differences.join("; ")
        );
        assert_eq!(
            comparison.original_instructions, expected.instructions,
            "{} instruction count",
            case.name
        );
    }
}
