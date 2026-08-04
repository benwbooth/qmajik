//! Generated-input oracle coverage for recovered GRAPHC public functions.
//!
//! These cases enter the linked executable and the Rust hook from the same
//! machine state. They check the public C ABI directly, including far-pointer
//! outputs and the exact private data offsets used by Borland's BGI module.

use std::path::PathBuf;

const BLOCK_SEGMENT: u16 = 0x5200;
const BLOCK_OFFSET: u16 = 0x0200;
const PROGRAM_DATA: u32 = 0x3_FE30;

struct Case {
    name: &'static str,
    image_offset: u32,
    args: Vec<u16>,
    data_bytes: Vec<(u16, u8)>,
    data_words: Vec<(u16, u16)>,
    expected_ax: Option<u16>,
    expected_data_words: Vec<(u16, u16)>,
    expected_block: Vec<u8>,
}

fn game_root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik")
}

fn output_pointer() -> Vec<u16> {
    vec![BLOCK_OFFSET, BLOCK_SEGMENT]
}

#[test]
fn recovered_bgi_publics_match_the_executable() {
    let root = game_root();
    let exe = std::fs::read(root.join("MAJIK.EXE")).expect("read MAJIK.EXE");
    let mut machine = dos::Machine::boot(&exe, root).expect("load MAJIK.EXE");

    let line = vec![0x01, 0x00, 0x34, 0x12, 0x03, 0x00];
    let fill = vec![0x0C, 0x00, 0x0E, 0x00];
    let pattern = vec![0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81];
    let palette: Vec<u8> = (0..17).map(|value| value ^ 0x5A).collect();
    let text: Vec<u8> = (0..10).map(|value| value * 7 + 3).collect();
    let mut aspect_args = output_pointer();
    aspect_args.extend([BLOCK_OFFSET + 4, BLOCK_SEGMENT]);
    let mode_args = |driver| {
        vec![
            driver,
            BLOCK_OFFSET,
            BLOCK_SEGMENT,
            BLOCK_OFFSET + 4,
            BLOCK_SEGMENT,
        ]
    };

    let cases = vec![
        Case {
            name: "getmaxx reads the active driver limit",
            image_offset: 0x1221,
            args: vec![],
            data_bytes: vec![],
            data_words: vec![(0x292, 0x0400), (0x0402, 0xBEEF)],
            expected_ax: Some(0xBEEF),
            expected_data_words: vec![],
            expected_block: vec![],
        },
        Case {
            name: "setgraphbufsize returns and replaces an inactive size",
            image_offset: 0x074F,
            args: vec![0x0800],
            data_bytes: vec![],
            data_words: vec![(0x101, 0x1000), (0x2C1, 0), (0x2AE, 0xAAAA)],
            expected_ax: Some(0x1000),
            expected_data_words: vec![(0x101, 0x0800), (0x2AE, 0xAAAA)],
            expected_block: vec![],
        },
        Case {
            name: "setgraphbufsize rejects a short buffer",
            image_offset: 0x074F,
            args: vec![255],
            data_bytes: vec![],
            data_words: vec![(0x101, 0x1000), (0x2C1, 0), (0x2AE, 0xAAAA)],
            expected_ax: Some(0x1000),
            expected_data_words: vec![(0x101, 0x1000), (0x2AE, 0xFFF5)],
            expected_block: vec![],
        },
        Case {
            name: "setgraphbufsize rejects an active registry",
            image_offset: 0x074F,
            args: vec![0x0800],
            data_bytes: vec![],
            data_words: vec![(0x101, 0x1000), (0x2C1, 3), (0x2AE, 0xAAAA)],
            expected_ax: Some(0x1000),
            expected_data_words: vec![(0x101, 0x1000), (0x2AE, 0xFFF5)],
            expected_block: vec![],
        },
        Case {
            name: "getmoderange maps the CGA range",
            image_offset: 0x077F,
            args: mode_args(1),
            data_bytes: vec![],
            data_words: vec![],
            expected_ax: None,
            expected_data_words: vec![],
            expected_block: vec![0, 0, 0xA5, 0xA5, 4, 0],
        },
        Case {
            name: "getmoderange maps the mode-three-only driver",
            image_offset: 0x077F,
            args: mode_args(5),
            data_bytes: vec![],
            data_words: vec![],
            expected_ax: None,
            expected_data_words: vec![],
            expected_block: vec![3, 0, 0xA5, 0xA5, 3, 0],
        },
        Case {
            name: "getmoderange rejects an unknown driver",
            image_offset: 0x077F,
            args: mode_args(11),
            data_bytes: vec![],
            data_words: vec![],
            expected_ax: None,
            expected_data_words: vec![],
            expected_block: vec![0xFF, 0xFF, 0xA5, 0xA5, 0xFF, 0xFF],
        },
        Case {
            name: "getmaxy reads the active driver limit",
            image_offset: 0x1230,
            args: vec![],
            data_bytes: vec![],
            data_words: vec![(0x292, 0x0400), (0x0404, 0xCAFE)],
            expected_ax: Some(0xCAFE),
            expected_data_words: vec![],
            expected_block: vec![],
        },
        Case {
            name: "getcolor zero extends the state byte",
            image_offset: 0x156C,
            args: vec![],
            data_bytes: vec![(0x2B8, 0xFE)],
            data_words: vec![],
            expected_ax: Some(0x00FE),
            expected_data_words: vec![],
            expected_block: vec![],
        },
        Case {
            name: "getbkcolor zero extends the state byte",
            image_offset: 0x1579,
            args: vec![],
            data_bytes: vec![(0x2BA, 0xAB)],
            data_words: vec![],
            expected_ax: Some(0x00AB),
            expected_data_words: vec![],
            expected_block: vec![],
        },
        Case {
            name: "getaspectratio writes both far outputs",
            image_offset: 0x14D2,
            args: aspect_args,
            data_bytes: vec![],
            data_words: vec![(0x2A8, 10_000), (0x2AA, 7_500)],
            expected_ax: None,
            expected_data_words: vec![],
            expected_block: vec![0x10, 0x27, 0xA5, 0xA5, 0x4C, 0x1D],
        },
        Case {
            name: "setaspectratio stores both arguments",
            image_offset: 0x14F0,
            args: vec![0x1234, 0xFEDC],
            data_bytes: vec![],
            data_words: vec![(0x2A8, 0xAAAA), (0x2AA, 0xBBBB)],
            expected_ax: None,
            expected_data_words: vec![(0x2A8, 0x1234), (0x2AA, 0xFEDC)],
            expected_block: vec![],
        },
        Case {
            name: "getlinesettings copies all six bytes",
            image_offset: 0x12DF,
            args: output_pointer(),
            data_bytes: line
                .iter()
                .copied()
                .enumerate()
                .map(|(index, byte)| (0x2D1 + index as u16, byte))
                .collect(),
            data_words: vec![],
            expected_ax: None,
            expected_data_words: vec![],
            expected_block: line,
        },
        Case {
            name: "getfillsettings copies both words",
            image_offset: 0x1394,
            args: output_pointer(),
            data_bytes: fill
                .iter()
                .copied()
                .enumerate()
                .map(|(index, byte)| (0x2D7 + index as u16, byte))
                .collect(),
            data_words: vec![],
            expected_ax: None,
            expected_data_words: vec![],
            expected_block: fill,
        },
        Case {
            name: "getfillpattern copies all eight rows",
            image_offset: 0x13E2,
            args: output_pointer(),
            data_bytes: pattern
                .iter()
                .copied()
                .enumerate()
                .map(|(index, byte)| (0x2DB + index as u16, byte))
                .collect(),
            data_words: vec![],
            expected_ax: None,
            expected_data_words: vec![],
            expected_block: pattern,
        },
        Case {
            name: "getpalette copies all seventeen bytes",
            image_offset: 0x166D,
            args: output_pointer(),
            data_bytes: palette
                .iter()
                .copied()
                .enumerate()
                .map(|(index, byte)| (0x2E3 + index as u16, byte))
                .collect(),
            data_words: vec![],
            expected_ax: None,
            expected_data_words: vec![],
            expected_block: palette,
        },
        Case {
            name: "gettextsettings copies all ten bytes",
            image_offset: 0x1741,
            args: output_pointer(),
            data_bytes: text
                .iter()
                .copied()
                .enumerate()
                .map(|(index, byte)| (0x2F4 + index as u16, byte))
                .collect(),
            data_words: vec![],
            expected_ax: None,
            expected_data_words: vec![],
            expected_block: text,
        },
    ];

    let image = x86::linear(dos::hooks::IMAGE_SEGMENT, 0);
    let data = image + PROGRAM_DATA;
    let block = x86::linear(BLOCK_SEGMENT, BLOCK_OFFSET);
    let stack_segment = machine.cpu.seg[x86::SS];
    let stack_top = machine.cpu.gpr[x86::SP].wrapping_sub(0x80);
    let mut failures = Vec::new();

    for case in cases {
        for index in 0..32 {
            machine.mem.write8(block + index, 0xA5);
        }
        for (offset, byte) in &case.data_bytes {
            machine.mem.write8(data + u32::from(*offset), *byte);
        }
        for (offset, word) in &case.data_words {
            machine.mem.write16(data + u32::from(*offset), *word);
        }

        machine.cpu.seg[x86::CS] = dos::hooks::IMAGE_SEGMENT;
        machine.cpu.seg[x86::DS] = 0x6000;
        machine.cpu.seg[x86::SS] = stack_segment;
        machine.cpu.ip = case.image_offset as u16;
        machine.cpu.gpr[x86::SP] = stack_top;
        machine.cpu.gpr[x86::AX] = 0xA1A2;
        machine.cpu.gpr[x86::BX] = 0xB1B2;
        machine.cpu.gpr[x86::CX] = 0xC1C2;
        machine.cpu.gpr[x86::DX] = 0xD1D2;
        machine.cpu.gpr[x86::BP] = 0x369C;
        machine.cpu.gpr[x86::SI] = 0x1357;
        machine.cpu.gpr[x86::DI] = 0x2468;

        let stack = x86::linear(stack_segment, stack_top);
        machine.mem.write16(stack, 0x0008);
        machine.mem.write16(stack + 2, 0x7000);
        for (index, value) in case.args.iter().copied().enumerate() {
            machine.mem.write16(stack + 4 + index as u32 * 2, value);
        }

        let hook = machine
            .hook_here()
            .unwrap_or_else(|| panic!("hook not installed for {}", case.name));
        let comparison = machine.shadow_call(&hook);
        if !comparison.agreed() {
            failures.push(format!(
                "{}: {}",
                case.name,
                comparison.differences.join("; ")
            ));
            continue;
        }

        if let Some(expected) = case.expected_ax {
            assert_eq!(machine.cpu.gpr[x86::AX], expected, "{} return", case.name);
        }
        for (offset, expected) in case.expected_data_words {
            assert_eq!(
                machine.mem.read16(data + u32::from(offset)),
                expected,
                "{} data word {offset:#X}",
                case.name
            );
        }
        for (index, expected) in case.expected_block.into_iter().enumerate() {
            assert_eq!(
                machine.mem.read8(block + index as u32),
                expected,
                "{} output byte {index}",
                case.name
            );
        }
    }

    assert!(
        failures.is_empty(),
        "GRAPHC public functions diverged:\n  {}",
        failures.join("\n  ")
    );
}
