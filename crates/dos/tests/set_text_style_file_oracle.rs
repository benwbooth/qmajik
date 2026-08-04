//! End-to-end oracle for `settextstyle` loading a real stroked font.
//!
//! As with `initgraph`, a normal shadow call cannot rewind host-side DOS file
//! handles and heap state. Two machines therefore start from the same
//! post-`initgraph` state. One emulates `settextstyle`, while the other ports
//! only that outer routine and leaves its heap and BGI-driver calls emulated.

use std::collections::BTreeSet;
use std::path::PathBuf;

const IMAGE_SEGMENT: u16 = dos::hooks::IMAGE_SEGMENT;
const GRAPHICS_DATA: u32 = 0x3_FE30;
const SET_TEXT_STYLE: u16 = 0x17EC;
const CALLER_SEGMENT: u16 = 0x3E35;
const AFTER_INIT_GRAPH: u16 = 0x00CB;

const FONT_ENTRIES: u32 = 0x105;
const FONT_ENTRY_ALLOCATION: u32 = 0;
const FONT_ENTRY_IMAGE: u32 = 4;
const FONT_ENTRY_ALLOCATION_SIZE: u32 = 8;

fn game_exe() -> Vec<u8> {
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik");
    std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE")
}

fn turbo_c_root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../recomp/toolchains/tc201/TC")
}

fn boot() -> dos::Machine {
    let mut machine = dos::Machine::boot(&game_exe(), turbo_c_root()).expect("load MAJIK.EXE");
    machine.port_mode = dos::PortMode::Emulate;
    machine
}

fn run_to(machine: &mut dos::Machine, segment: u16, offset: u16) {
    for _ in 0..20_000_000 {
        if machine.cpu.seg[1] == segment && machine.cpu.ip == offset {
            return;
        }
        if let Some(stop) = machine.step() {
            panic!(
                "machine stopped at {} before {segment:04X}:{offset:04X}: {stop}",
                machine.location()
            );
        }
    }
    panic!("did not reach {segment:04X}:{offset:04X}");
}

fn push_arguments(machine: &mut dos::Machine, arguments: &[u16]) {
    for argument in arguments.iter().rev() {
        let sp = machine.cpu.gpr[4].wrapping_sub(2);
        machine.cpu.gpr[4] = sp;
        let at = (u32::from(machine.cpu.seg[2]) << 4) + u32::from(sp);
        machine.mem.write16(at, *argument);
    }
}

fn call_set_text_style(machine: &mut dos::Machine, font: u16, direction: u16, size: u16) {
    push_arguments(machine, &[font, direction, size]);
    machine.call_far(IMAGE_SEGMENT, SET_TEXT_STYLE);
    machine.cpu.gpr[4] = machine.cpu.gpr[4].wrapping_add(6);
}

fn far_bytes(machine: &dos::Machine, pointer_at: u32, size: usize) -> Vec<u8> {
    let offset = machine.mem.read16(pointer_at);
    let segment = machine.mem.read16(pointer_at + 2);
    let at = (u32::from(segment) << 4) + u32::from(offset);
    (0..size)
        .map(|index| machine.mem.read8(at + index as u32))
        .collect()
}

#[test]
fn native_settextstyle_loads_the_real_triplex_font() {
    let mut original = boot();
    let mut native = boot();
    run_to(&mut original, CALLER_SEGMENT, AFTER_INIT_GRAPH);
    run_to(&mut native, CALLER_SEGMENT, AFTER_INIT_GRAPH);

    let original_started = original.instructions;
    call_set_text_style(&mut original, 1, 0, 4);

    native.port_filter = Some(BTreeSet::from(["set_text_style"]));
    native.port_mode = dos::PortMode::Port;
    let native_started = native.instructions;
    call_set_text_style(&mut native, 1, 0, 4);

    let original_cost = original.instructions - original_started;
    let native_cost = native.instructions - native_started;

    let image = u32::from(IMAGE_SEGMENT) << 4;
    let base = image + GRAPHICS_DATA;
    let original_state: Vec<u8> = (0x94..0x480)
        .map(|offset| original.mem.read8(base + offset))
        .collect();
    let native_state: Vec<u8> = (0x94..0x480)
        .map(|offset| native.mem.read8(base + offset))
        .collect();
    assert_eq!(native_state, original_state, "GRAPHC data state");

    let entry = base + FONT_ENTRIES;
    let allocation_size = usize::from(original.mem.read16(entry + FONT_ENTRY_ALLOCATION_SIZE));
    assert_ne!(allocation_size, 0, "TRIP.CHR allocation");
    assert_eq!(
        native.mem.read16(entry + FONT_ENTRY_ALLOCATION_SIZE),
        allocation_size as u16,
        "font allocation size"
    );
    assert_eq!(
        far_bytes(&native, entry + FONT_ENTRY_ALLOCATION, allocation_size,),
        far_bytes(&original, entry + FONT_ENTRY_ALLOCATION, allocation_size,),
        "allocated TRIP.CHR block"
    );

    let font_size = allocation_size - 16;
    assert_eq!(
        far_bytes(&native, entry + FONT_ENTRY_IMAGE, font_size),
        far_bytes(&original, entry + FONT_ENTRY_IMAGE, font_size),
        "paragraph-aligned and registered TRIP.CHR image"
    );
    assert_eq!(
        native_cost, original_cost,
        "settextstyle instruction timing"
    );
}
