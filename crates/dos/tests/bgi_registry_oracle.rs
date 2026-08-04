//! Executable-oracle coverage for GRAPHC string and registry routines.
//!
//! These functions do not need a display driver. The useful boundary is their
//! exact mutation of caller strings, module-owned buffers, and registry
//! records, so each case runs the linked executable and native Rust hook from
//! the same bytes and then inspects the committed native result.

use std::path::PathBuf;

const BLOCK_SEGMENT: u16 = 0x5200;
const BLOCK_OFFSET: u16 = 0x0200;
const PROGRAM_DATA: u32 = 0x3_FE30;

fn game_root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik")
}

fn boot() -> dos::Machine {
    let root = game_root();
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    dos::Machine::boot(&exe, root).expect("load MAJIK.EXE")
}

fn write_bytes(machine: &mut dos::Machine, at: u32, bytes: &[u8]) {
    for (index, byte) in bytes.iter().copied().enumerate() {
        machine.mem.write8(at + index as u32, byte);
    }
}

fn read_c_string(machine: &dos::Machine, at: u32) -> String {
    let mut bytes = Vec::new();
    let mut at = at;
    loop {
        let byte = machine.mem.read8(at);
        if byte == 0 {
            return String::from_utf8(bytes).expect("ASCII BGI message");
        }
        bytes.push(byte);
        at += 1;
    }
}

fn shadow(
    machine: &mut dos::Machine,
    stack_top: u16,
    image_offset: u32,
    far: bool,
    args: &[u16],
) -> dos::hooks::Comparison {
    machine.cpu.seg[x86::CS] = dos::hooks::IMAGE_SEGMENT;
    machine.cpu.seg[x86::DS] = if far { 0x6000 } else { 0x47F3 };
    machine.cpu.seg[x86::SS] = 0x7000;
    machine.cpu.seg[x86::ES] = 0xE1E2;
    machine.cpu.ip = image_offset as u16;
    machine.cpu.gpr[x86::SP] = stack_top;
    machine.cpu.gpr[x86::AX] = 0xA1A2;
    machine.cpu.gpr[x86::BX] = 0xB1B2;
    machine.cpu.gpr[x86::CX] = 0xC1C2;
    machine.cpu.gpr[x86::DX] = 0xD1D2;
    machine.cpu.gpr[x86::BP] = 0x369C;
    machine.cpu.gpr[x86::SI] = 0x1357;
    machine.cpu.gpr[x86::DI] = 0x2468;

    let stack = x86::linear(0x7000, stack_top);
    machine.mem.write16(stack, 0x0008);
    let argument_start = if far {
        machine.mem.write16(stack + 2, 0x7100);
        4
    } else {
        2
    };
    for (index, value) in args.iter().copied().enumerate() {
        machine
            .mem
            .write16(stack + argument_start + index as u32 * 2, value);
    }

    let hook = machine
        .hook_here()
        .unwrap_or_else(|| panic!("hook not installed at {image_offset:#X}"));
    machine.shadow_call(&hook)
}

#[test]
fn graphics_error_strings_match_the_executable() {
    let mut machine = boot();
    let image = x86::linear(dos::hooks::IMAGE_SEGMENT, 0);
    let data = image + PROGRAM_DATA;
    let stack_top = 0xF000;

    for (value, expected, cursor) in [(0, "0", 0x0409), (65521, "65521", 0x0405)] {
        write_bytes(&mut machine, data + 0x405, &[0xCC; 6]);
        let comparison = shadow(&mut machine, stack_top, 0x01C4, false, &[value]);
        assert_eq!(
            comparison.original_instructions,
            if value == 0 { 25 } else { 77 },
            "format {value} instruction cost"
        );
        assert!(
            comparison.agreed(),
            "format {value}: {}",
            comparison.differences.join("; ")
        );
        assert_eq!(machine.cpu.gpr[x86::AX], cursor);
        assert_eq!(read_c_string(&machine, data + u32::from(cursor)), expected);
    }

    write_bytes(&mut machine, data + 0x0A3, b"VGA.BGI\0");
    write_bytes(&mut machine, data + 0x09A, b"TRIP.CHR\0");
    for (error, expected) in [
        (0, "No error"),
        (1, "Graphics error (1)"),
        (12, "Graphics error (12)"),
        (0xFFFF, "(BGI) graphics not installed"),
        (0xFFFE, "Graphics hardware not detected"),
        (0xFFFD, "Device driver file not found (VGA.BGI)"),
        (0xFFFC, "Invalid device driver file (VGA.BGI)"),
        (0xFFFB, "Not enough memory to load driver"),
        (0xFFFA, "Out of memory in scan fill"),
        (0xFFF9, "Out of memory in flood fill"),
        (0xFFF8, "Font file not found (TRIP.CHR)"),
        (0xFFF7, "Not enough memory to load font"),
        (0xFFF6, "Invalid graphics mode for selected driver"),
        (0xFFF5, "Graphics error"),
        (0xFFF4, "Graphics I/O error"),
        (0xFFF3, "Invalid font file (TRIP.CHR)"),
        (0xFFF2, "Invalid font number"),
        (0xFFF1, "Graphics error (65521)"),
        (0xFFF0, "Invalid Printer Initialize"),
        (0xFFEF, "Printer Module Not Linked"),
        (0xFFEE, "Invalid File Version Number"),
    ] {
        write_bytes(&mut machine, data + 0x40D, &[0xCC; 100]);
        let comparison = shadow(&mut machine, stack_top, 0x0357, true, &[error]);
        let expected_cost = match error {
            0 => 81,
            1 => 189,
            12 => 206,
            0xFFFF => 161,
            0xFFFE => 169,
            0xFFFD => 243,
            0xFFFC => 234,
            0xFFFB => 177,
            0xFFFA => 153,
            0xFFF9 => 157,
            0xFFF8 => 211,
            0xFFF7 => 169,
            0xFFF6 => 213,
            0xFFF5 => 105,
            0xFFF4 => 121,
            0xFFF3 => 202,
            0xFFF2 => 125,
            0xFFF1 => 259,
            0xFFF0 => 153,
            0xFFEF => 149,
            0xFFEE => 157,
            _ => unreachable!(),
        };
        assert_eq!(
            comparison.original_instructions, expected_cost,
            "grapherrormsg {error:#06X} instruction cost"
        );
        assert!(
            comparison.agreed(),
            "grapherrormsg {error:#06X}: {}",
            comparison.differences.join("; ")
        );
        assert_eq!(
            (machine.cpu.gpr[x86::DX], machine.cpu.gpr[x86::AX]),
            (0x47F3, 0x040D)
        );
        assert_eq!(read_c_string(&machine, data + 0x40D), expected);
    }
}

#[test]
fn user_driver_registry_matches_the_executable() {
    const DRIVER_COUNT: u32 = 0x2FE;
    const DRIVER_ENTRIES: u32 = 0x300;
    const ENTRY_BYTES: u32 = 26;

    let mut machine = boot();
    let image = x86::linear(dos::hooks::IMAGE_SEGMENT, 0);
    let data = image + PROGRAM_DATA;
    let input = x86::linear(BLOCK_SEGMENT, BLOCK_OFFSET);
    let stack_top = 0xF000;

    for scenario in ["new", "existing", "full"] {
        write_bytes(&mut machine, input, &[0; 32]);
        write_bytes(&mut machine, data + DRIVER_ENTRIES, &[0; 260]);
        machine.mem.write16(data + 0x2AE, 0xAAAA);
        let count = match scenario {
            "new" | "existing" => 1,
            "full" => 10,
            _ => unreachable!(),
        };
        machine.mem.write16(data + DRIVER_COUNT, count);
        write_bytes(&mut machine, data + DRIVER_ENTRIES, b"CGA\0");

        let supplied = if scenario == "existing" {
            write_bytes(&mut machine, data + DRIVER_ENTRIES, b"VGA\0");
            b"vga   \0".as_slice()
        } else {
            b"vesa   \0".as_slice()
        };
        write_bytes(&mut machine, input, supplied);

        let comparison = shadow(
            &mut machine,
            stack_top,
            0x0D91,
            true,
            &[BLOCK_OFFSET, BLOCK_SEGMENT, 0x3456, 0x5678],
        );
        assert_eq!(
            comparison.original_instructions,
            match scenario {
                "new" => 262,
                "existing" => 161,
                "full" => 471,
                _ => unreachable!(),
            },
            "installuserdriver {scenario} instruction cost"
        );
        assert!(
            comparison.agreed(),
            "installuserdriver {scenario}: {}",
            comparison.differences.join("; ")
        );

        let expected_name = if scenario == "existing" {
            "VGA"
        } else {
            "VESA"
        };
        assert_eq!(read_c_string(&machine, input), expected_name);
        match scenario {
            "new" => {
                let entry = data + DRIVER_ENTRIES + ENTRY_BYTES;
                assert_eq!(machine.cpu.gpr[x86::AX], 1);
                assert_eq!(machine.mem.read16(data + DRIVER_COUNT), 2);
                assert_eq!(read_c_string(&machine, entry), "VESA");
                assert_eq!(read_c_string(&machine, entry + 9), "VESA");
                assert_eq!(
                    (
                        machine.mem.read16(entry + 20),
                        machine.mem.read16(entry + 18)
                    ),
                    (0x5678, 0x3456)
                );
            }
            "existing" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 1);
                assert_eq!(
                    (
                        machine.mem.read16(data + DRIVER_ENTRIES + 20),
                        machine.mem.read16(data + DRIVER_ENTRIES + 18)
                    ),
                    (0x5678, 0x3456)
                );
            }
            "full" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 0xFFF5);
                assert_eq!(machine.mem.read16(data + 0x2AE), 0xFFF5);
            }
            _ => unreachable!(),
        }
    }
}

#[test]
fn user_font_registry_matches_the_executable() {
    const FONT_COUNT: u32 = 0x103;
    const FONT_ENTRIES: u32 = 0x105;
    const ENTRY_BYTES: u32 = 15;
    const ENTRY_NAME: u32 = 10;

    let mut machine = boot();
    let image = x86::linear(dos::hooks::IMAGE_SEGMENT, 0);
    let data = image + PROGRAM_DATA;
    let external_input = x86::linear(BLOCK_SEGMENT, BLOCK_OFFSET);
    let stack_top = 0xF000;

    for scenario in ["new_external", "new_local", "existing", "full"] {
        write_bytes(&mut machine, external_input, &[0; 32]);
        write_bytes(&mut machine, data + u32::from(BLOCK_OFFSET), &[0; 32]);
        machine.mem.write16(data + 0x2AE, 0xAAAA);
        machine
            .mem
            .write16(data + FONT_COUNT, if scenario == "full" { 20 } else { 10 });
        let supplied = match scenario {
            "existing" => b"trip   \0".as_slice(),
            "full" => b"zzzz   \0".as_slice(),
            _ => b"mine   \0".as_slice(),
        };
        let (input, input_segment) = if scenario == "new_local" {
            (data + u32::from(BLOCK_OFFSET), 0x47F3)
        } else {
            (external_input, BLOCK_SEGMENT)
        };
        write_bytes(&mut machine, input, supplied);

        let comparison = shadow(
            &mut machine,
            stack_top,
            0x0E7F,
            true,
            &[BLOCK_OFFSET, input_segment],
        );
        assert_eq!(
            comparison.original_instructions,
            match scenario {
                "new_external" | "new_local" => 483,
                "existing" => 160,
                "full" => 811,
                _ => unreachable!(),
            },
            "installuserfont {scenario} instruction cost"
        );
        assert!(
            comparison.agreed(),
            "installuserfont {scenario}: {}",
            comparison.differences.join("; ")
        );

        let expected_name = match scenario {
            "existing" => "TRIP",
            "full" => "ZZZZ",
            _ => "MINE",
        };
        assert_eq!(read_c_string(&machine, input), expected_name);
        match scenario {
            "new_external" | "new_local" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 11);
                assert_eq!(machine.mem.read16(data + FONT_COUNT), 11);
                let name = data + FONT_ENTRIES + 10 * ENTRY_BYTES + ENTRY_NAME;
                let registered = (0..4)
                    .map(|index| machine.mem.read8(name + index))
                    .collect::<Vec<_>>();
                if scenario == "new_local" {
                    assert_eq!(registered, b"MINE");
                } else {
                    assert_eq!(registered, [0; 4]);
                }
            }
            "existing" => assert_eq!(machine.cpu.gpr[x86::AX], 1),
            "full" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 0xFFF5);
                assert_eq!(machine.mem.read16(data + 0x2AE), 0xFFF5);
            }
            _ => unreachable!(),
        }
    }
}

#[test]
fn far_bgi_font_images_match_the_executable() {
    const FONT_ENTRIES: u32 = 0x105;
    const ENTRY_BYTES: u32 = 15;
    const ENTRY_NAME: u32 = 10;

    let mut machine = boot();
    let image = x86::linear(dos::hooks::IMAGE_SEGMENT, 0);
    let data = image + PROGRAM_DATA;
    let input = x86::linear(BLOCK_SEGMENT, BLOCK_OFFSET);
    let stack_top = 0xF000;

    for scenario in ["invalid_magic", "invalid_header", "missing", "match"] {
        write_bytes(&mut machine, input, &[0; 128]);
        machine.mem.write16(data + 0x2AE, 0xAAAA);
        for index in 0..20u32 {
            let entry = data + FONT_ENTRIES + index * ENTRY_BYTES;
            machine.mem.write16(entry, 0);
            machine.mem.write16(entry + 2, 0);
            machine.mem.write16(entry + 4, 0);
            machine.mem.write16(entry + 6, 0);
            machine.mem.write16(entry + 8, 0);
        }

        if scenario != "invalid_magic" {
            write_bytes(&mut machine, input, &[0x50, 0x4B, b'X', b'X', 0x1A]);
            let header = input + 5;
            machine.mem.write16(header, 0x0020);
            write_bytes(
                &mut machine,
                header + 2,
                if scenario == "missing" {
                    b"ZZZZ"
                } else {
                    b"TRIP"
                },
            );
            machine.mem.write16(header + 6, 16);
            machine
                .mem
                .write8(header + 8, u8::from(scenario != "invalid_header"));
            machine.mem.write8(header + 10, 1);
        }

        let comparison = shadow(
            &mut machine,
            stack_top,
            0x0669,
            true,
            &[BLOCK_OFFSET, BLOCK_SEGMENT],
        );
        let expected_cost = match scenario {
            "invalid_magic" => 20,
            "invalid_header" => 30,
            "missing" => 381,
            "match" => 115,
            _ => unreachable!(),
        };
        assert_eq!(
            comparison.original_instructions, expected_cost,
            "registerfarbgifont {scenario} instruction cost"
        );
        assert!(
            comparison.agreed(),
            "registerfarbgifont {scenario}: {}",
            comparison.differences.join("; ")
        );

        match scenario {
            "invalid_magic" | "invalid_header" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 0xFFF3);
                assert_eq!(machine.mem.read16(data + 0x2AE), 0xFFF3);
            }
            "missing" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 0xFFF5);
                assert_eq!(machine.mem.read16(data + 0x2AE), 0xFFF5);
            }
            "match" => {
                let entry = data + FONT_ENTRIES;
                assert_eq!(machine.cpu.gpr[x86::AX], 1);
                assert_eq!(
                    (machine.mem.read16(entry + 6), machine.mem.read16(entry + 4)),
                    (0x5222, 0)
                );
                assert_eq!(machine.mem.read16(entry + 8), 0);
                assert_eq!(
                    (0..4)
                        .map(|index| machine.mem.read8(entry + ENTRY_NAME + index))
                        .collect::<Vec<_>>(),
                    b"TRIP"
                );
            }
            _ => unreachable!(),
        }
    }
}

#[test]
fn far_bgi_driver_images_match_the_executable() {
    const DRIVER_COUNT: u32 = 0x2FE;
    const DRIVER_ENTRIES: u32 = 0x300;
    const ENTRY_FILE_NAME: u32 = 9;
    const ENTRY_ALLOCATION: u32 = 22;

    let mut machine = boot();
    let image = x86::linear(dos::hooks::IMAGE_SEGMENT, 0);
    let data = image + PROGRAM_DATA;
    let input = x86::linear(BLOCK_SEGMENT, BLOCK_OFFSET);
    let stack_top = 0xF000;

    for scenario in [
        "registry",
        "invalid_magic",
        "invalid_version",
        "missing",
        "match",
    ] {
        write_bytes(&mut machine, input, &[0; 512]);
        write_bytes(&mut machine, data + DRIVER_ENTRIES, &[0; 26]);
        machine.mem.write16(data + DRIVER_COUNT, 1);
        machine
            .mem
            .write16(data + 0x2C1, if scenario == "registry" { 3 } else { 0 });
        machine.mem.write16(data + 0x2AE, 0xAAAA);
        write_bytes(
            &mut machine,
            data + DRIVER_ENTRIES + ENTRY_FILE_NAME,
            b"TEST\0\0\0\0",
        );

        if scenario != "invalid_magic" {
            machine.mem.write16(input, 0x6B70);
        }
        let header = input + 0x80;
        machine.mem.write16(header, 0x0020);
        machine.mem.write16(header + 4, 16);
        machine.mem.write8(
            header + 6,
            if scenario == "invalid_version" { 1 } else { 2 },
        );
        machine.mem.write8(header + 8, 1);
        write_bytes(
            &mut machine,
            header + 11,
            if scenario == "missing" {
                b"NOPE\0\0\0\0"
            } else {
                b"TEST\0\0\0\0"
            },
        );

        let comparison = shadow(
            &mut machine,
            stack_top,
            0x05AB,
            true,
            &[BLOCK_OFFSET, BLOCK_SEGMENT],
        );
        let expected_cost = match scenario {
            "registry" => 21,
            "invalid_magic" => 24,
            "invalid_version" => 27,
            "missing" => 69,
            "match" => 106,
            _ => unreachable!(),
        };
        assert_eq!(
            comparison.original_instructions, expected_cost,
            "registerfarbgidriver {scenario} instruction cost"
        );
        assert!(
            comparison.agreed(),
            "registerfarbgidriver {scenario}: {}",
            comparison.differences.join("; ")
        );

        match scenario {
            "registry" | "missing" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 0xFFF5);
                assert_eq!(machine.mem.read16(data + 0x2AE), 0xFFF5);
            }
            "invalid_magic" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 0xFFFC);
                assert_eq!(machine.mem.read16(data + 0x2AE), 0xFFFC);
            }
            "invalid_version" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 0xFFEE);
                assert_eq!(machine.mem.read16(data + 0x2AE), 0xFFEE);
            }
            "match" => {
                assert_eq!(machine.cpu.gpr[x86::AX], 0);
                assert_eq!(machine.mem.read16(data + 0x2AE), 0);
                assert_eq!(
                    (
                        machine
                            .mem
                            .read16(data + DRIVER_ENTRIES + ENTRY_ALLOCATION + 2),
                        machine.mem.read16(data + DRIVER_ENTRIES + ENTRY_ALLOCATION)
                    ),
                    (0x5222, 0)
                );
            }
            _ => unreachable!(),
        }
    }
}

#[test]
fn graph_not_installed_prints_and_terminates_without_returning() {
    for (registry, expected) in [
        (0, "BGI Error: Graphics not initialized (use 'initgraph')"),
        (1, "BGI Error: Not in graphics mode"),
    ] {
        let mut machine = boot();
        let image = x86::linear(dos::hooks::IMAGE_SEGMENT, 0);
        machine.mem.write16(image + PROGRAM_DATA + 0x2C1, registry);
        machine.cpu.seg[x86::CS] = dos::hooks::IMAGE_SEGMENT;
        machine.cpu.seg[x86::DS] = 0x47F3;
        machine.cpu.seg[x86::SS] = 0x7000;
        machine.cpu.ip = 0x04E3;
        machine.cpu.gpr[x86::SP] = 0xF000;

        assert!(
            matches!(machine.step(), Some(dos::Stop::Exited(0xFF))),
            "registry {registry} must exit"
        );
        let rendered = String::from_utf8(machine.dos.console.clone()).expect("ASCII BGI output");
        assert!(rendered.contains(expected), "registry {registry} message");
    }
}
