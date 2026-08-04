//! End-to-end oracle for the real `initgraph` success path.
//!
//! The ordinary shadow call cannot rewind host-side DOS file handles after it
//! lets the original load EGAVGA.BGI. Instead two machines are brought to the
//! same call site with every port disabled; one emulates only this call and the
//! other takes the native hook. Stable GRAPHC state, loaded driver bytes,
//! graphics buffer and the resulting adapter image are then compared.

use std::path::PathBuf;

const IMAGE_SEGMENT: u16 = dos::hooks::IMAGE_SEGMENT;
const GRAPHICS_DATA: u32 = 0x3_FE30;
const INIT_GRAPH: u16 = 0x0B29;
const CALLER_SEGMENT: u16 = 0x3E35;
const AFTER_INIT_GRAPH: u16 = 0x00CB;

fn game_root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik")
}

fn boot() -> dos::Machine {
    let root = game_root();
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");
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

fn far_bytes(machine: &dos::Machine, pointer_at: u32, size: usize) -> Vec<u8> {
    let offset = machine.mem.read16(pointer_at);
    let segment = machine.mem.read16(pointer_at + 2);
    let at = (u32::from(segment) << 4) + u32::from(offset);
    (0..size)
        .map(|index| machine.mem.read8(at + index as u32))
        .collect()
}

#[test]
fn native_initgraph_matches_the_real_egavga_initialization() {
    let mut original = boot();
    let mut native = boot();
    run_to(&mut original, IMAGE_SEGMENT, INIT_GRAPH);
    run_to(&mut native, IMAGE_SEGMENT, INIT_GRAPH);
    let original_started = original.instructions;
    let native_started = native.instructions;

    native.port_mode = dos::PortMode::Port;
    run_to(&mut original, CALLER_SEGMENT, AFTER_INIT_GRAPH);
    run_to(&mut native, CALLER_SEGMENT, AFTER_INIT_GRAPH);
    assert_eq!(
        native.instructions - native_started,
        original.instructions - original_started,
        "initgraph instruction timing"
    );

    let image = u32::from(IMAGE_SEGMENT) << 4;
    let base = image + GRAPHICS_DATA;
    let original_state: Vec<u8> = (0x94..0x480)
        .map(|offset| original.mem.read8(base + offset))
        .collect();
    let native_state: Vec<u8> = (0x94..0x480)
        .map(|offset| native.mem.read8(base + offset))
        .collect();
    assert_eq!(native_state, original_state, "GRAPHC data state");

    let driver_size = usize::from(original.mem.read16(base + 0x2A2));
    assert_eq!(
        native.mem.read16(base + 0x2A2),
        driver_size as u16,
        "driver allocation size"
    );
    assert_eq!(
        far_bytes(&native, base + 0x29E, driver_size),
        far_bytes(&original, base + 0x29E, driver_size),
        "loaded and relocated EGAVGA.BGI image"
    );

    let buffer_size = usize::from(original.mem.read16(base + 0x101));
    assert_eq!(
        far_bytes(&native, base + 0x2A4, buffer_size),
        far_bytes(&original, base + 0x2A4, buffer_size),
        "BGI graphics buffer"
    );
    assert_eq!(native.video_mode, original.video_mode, "BIOS video mode");
    assert_eq!(
        native.mem.ega.to_indexed(640, 350),
        original.mem.ega.to_indexed(640, 350),
        "adapter image immediately after initgraph"
    );
}
