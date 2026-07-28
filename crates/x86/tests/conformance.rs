//! Conformance against hardware-captured 8088 instruction vectors.
//!
//! Each vector is a full pre-state (registers, flags, sparse RAM), the
//! instruction bytes, and the post-state that a real Intel 8088 produced. We
//! load the pre-state, execute exactly one instruction, and require an exact
//! match — modulo the flag bits that the corpus marks undefined for that
//! opcode, which real silicon leaves in an unspecified state.
//!
//! Data does not ship with the repo (792 MB). Run `./tools/fetch-cpu-tests.sh`
//! first; without it these tests skip loudly rather than passing vacuously.

use std::collections::BTreeMap;
use std::fs::File;
use std::io::Read;
use std::path::{Path, PathBuf};

use flate2::read::GzDecoder;
use serde_json::Value;
use x86::{Bus, Cpu, FlatBus};

fn testdata_dir() -> PathBuf {
    match std::env::var_os("X86_TESTS_DIR") {
        Some(d) => PathBuf::from(d),
        None => Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../testdata/8088")
            .canonicalize()
            .unwrap_or_else(|_| PathBuf::from("testdata/8088")),
    }
}

fn read_json_gz(path: &Path) -> Value {
    let file = File::open(path).unwrap_or_else(|e| panic!("open {}: {e}", path.display()));
    let mut text = String::new();
    GzDecoder::new(file)
        .read_to_string(&mut text)
        .unwrap_or_else(|e| panic!("gunzip {}: {e}", path.display()));
    serde_json::from_str(&text).unwrap_or_else(|e| panic!("parse {}: {e}", path.display()))
}

/// Which flag bits to compare for a given opcode (and `mod reg r/m` reg field).
///
/// The corpus records, per opcode, which flags the hardware leaves undefined.
/// Comparing those would be testing noise.
struct FlagMasks {
    /// Keyed by opcode, then by reg-field extension where the opcode is a group.
    by_opcode: BTreeMap<u8, OpcodeMask>,
}

enum OpcodeMask {
    Flat { mask: u16, testable: bool },
    Group(BTreeMap<u8, (u16, bool)>),
}

impl FlagMasks {
    fn load(dir: &Path) -> FlagMasks {
        let meta = read_json_gz_or_plain(&dir.join("metadata.json"));
        let opcodes = meta["opcodes"].as_object().expect("metadata.opcodes");
        let mut by_opcode = BTreeMap::new();

        for (key, val) in opcodes {
            let Ok(op) = u8::from_str_radix(key, 16) else {
                continue;
            };
            let entry = match val.get("reg").and_then(|r| r.as_object()) {
                Some(regs) => {
                    let mut m = BTreeMap::new();
                    for (rk, rv) in regs {
                        let Ok(r) = rk.parse::<u8>() else { continue };
                        m.insert(r, (mask_of(rv), testable(rv)));
                    }
                    OpcodeMask::Group(m)
                }
                None => OpcodeMask::Flat {
                    mask: mask_of(val),
                    testable: testable(val),
                },
            };
            by_opcode.insert(op, entry);
        }

        FlagMasks { by_opcode }
    }

    fn lookup(&self, opcode: u8, reg: Option<u8>) -> (u16, bool) {
        match self.by_opcode.get(&opcode) {
            None => (0xFFFF, true),
            Some(OpcodeMask::Flat { mask, testable }) => (*mask, *testable),
            Some(OpcodeMask::Group(m)) => match reg.and_then(|r| m.get(&r)) {
                Some((mask, t)) => (*mask, *t),
                None => (0xFFFF, true),
            },
        }
    }
}

fn mask_of(v: &Value) -> u16 {
    v.get("flags-mask")
        .and_then(|m| m.as_u64())
        .map(|m| m as u16)
        .unwrap_or(0xFFFF)
}

/// `undefined` opcodes do whatever the silicon's microcode fell into, and the
/// FPU escapes need a coprocessor we do not model. Neither is worth matching:
/// the game cannot contain them (Turbo C emits neither, and there is no FP in
/// the binary), so a mismatch there would be noise, not signal.
fn testable(v: &Value) -> bool {
    !matches!(
        v.get("status").and_then(|s| s.as_str()),
        Some("undefined") | Some("fpu") | Some("prefix")
    )
}

fn read_json_gz_or_plain(path: &Path) -> Value {
    let mut raw = Vec::new();
    File::open(path)
        .unwrap_or_else(|e| panic!("open {}: {e}", path.display()))
        .read_to_end(&mut raw)
        .unwrap();
    if raw.starts_with(&[0x1f, 0x8b]) {
        let mut text = String::new();
        GzDecoder::new(&raw[..]).read_to_string(&mut text).unwrap();
        serde_json::from_str(&text).unwrap()
    } else {
        serde_json::from_slice(&raw).unwrap()
    }
}

fn reg_of(v: &Value, name: &str) -> Option<u16> {
    v.get(name).and_then(|x| x.as_u64()).map(|x| x as u16)
}

struct Failure {
    name: String,
    detail: String,
}

/// Run every vector in one opcode file. Returns (ran, failures).
fn run_file(path: &Path, masks: &FlagMasks) -> (usize, Vec<Failure>) {
    let tests = read_json_gz(path);
    let tests = tests.as_array().expect("test file is an array");

    let mut failures = Vec::new();
    let mut ran = 0;

    for t in tests {
        let bytes: Vec<u8> = t["bytes"]
            .as_array()
            .expect("bytes")
            .iter()
            .map(|b| b.as_u64().unwrap() as u8)
            .collect();

        // The opcode for mask lookup is the first non-prefix byte, and the
        // reg-field extension comes from the byte after it.
        let mut idx = 0;
        while idx < bytes.len()
            && matches!(
                bytes[idx],
                0x26 | 0x2E | 0x36 | 0x3E | 0xF0 | 0xF1 | 0xF2 | 0xF3
            )
        {
            idx += 1;
        }
        let opcode = bytes.get(idx).copied().unwrap_or(0);
        let reg = bytes.get(idx + 1).map(|m| (m >> 3) & 7);
        let (flag_mask, is_testable) = masks.lookup(opcode, reg);
        if !is_testable {
            continue;
        }

        let init = &t["initial"];
        let fin = &t["final"];

        let mut cpu = Cpu::new();
        let mut bus = FlatBus::new();

        let init_regs = &init["regs"];
        cpu.gpr[x86_reg::AX] = reg_of(init_regs, "ax").unwrap_or(0);
        cpu.gpr[x86_reg::CX] = reg_of(init_regs, "cx").unwrap_or(0);
        cpu.gpr[x86_reg::DX] = reg_of(init_regs, "dx").unwrap_or(0);
        cpu.gpr[x86_reg::BX] = reg_of(init_regs, "bx").unwrap_or(0);
        cpu.gpr[x86_reg::SP] = reg_of(init_regs, "sp").unwrap_or(0);
        cpu.gpr[x86_reg::BP] = reg_of(init_regs, "bp").unwrap_or(0);
        cpu.gpr[x86_reg::SI] = reg_of(init_regs, "si").unwrap_or(0);
        cpu.gpr[x86_reg::DI] = reg_of(init_regs, "di").unwrap_or(0);
        cpu.seg[x86_reg::ES] = reg_of(init_regs, "es").unwrap_or(0);
        cpu.seg[x86_reg::CS] = reg_of(init_regs, "cs").unwrap_or(0);
        cpu.seg[x86_reg::SS] = reg_of(init_regs, "ss").unwrap_or(0);
        cpu.seg[x86_reg::DS] = reg_of(init_regs, "ds").unwrap_or(0);
        cpu.ip = reg_of(init_regs, "ip").unwrap_or(0);
        cpu.flags = reg_of(init_regs, "flags").unwrap_or(0);

        // `final` lists only what changed, so expectations start from the
        // initial contents and get overwritten by the recorded deltas.
        let mut want_mem: BTreeMap<u32, u8> = BTreeMap::new();
        for cell in init["ram"].as_array().expect("initial.ram") {
            let a = cell[0].as_u64().unwrap() as u32;
            let v = cell[1].as_u64().unwrap() as u8;
            bus.write8(a, v);
            want_mem.insert(a, v);
        }
        for cell in fin["ram"].as_array().expect("final.ram") {
            let a = cell[0].as_u64().unwrap() as u32;
            let v = cell[1].as_u64().unwrap() as u8;
            want_mem.insert(a, v);
        }

        let before = cpu.clone();
        ran += 1;

        if let Err(e) = cpu.step(&mut bus) {
            failures.push(Failure {
                name: t["name"].as_str().unwrap_or("?").to_string(),
                detail: format!("step error: {e}"),
            });
            continue;
        }

        // ---- compare registers ----
        let fr = &fin["regs"];
        let mut problems: Vec<String> = Vec::new();
        let gprs = [
            ("ax", x86_reg::AX),
            ("cx", x86_reg::CX),
            ("dx", x86_reg::DX),
            ("bx", x86_reg::BX),
            ("sp", x86_reg::SP),
            ("bp", x86_reg::BP),
            ("si", x86_reg::SI),
            ("di", x86_reg::DI),
        ];
        for (name, idx) in gprs {
            let want = reg_of(fr, name).unwrap_or(before.gpr[idx]);
            if cpu.gpr[idx] != want {
                problems.push(format!("{name}: got {:04X} want {want:04X}", cpu.gpr[idx]));
            }
        }
        for (name, idx) in [
            ("es", x86_reg::ES),
            ("cs", x86_reg::CS),
            ("ss", x86_reg::SS),
            ("ds", x86_reg::DS),
        ] {
            let want = reg_of(fr, name).unwrap_or(before.seg[idx]);
            if cpu.seg[idx] != want {
                problems.push(format!("{name}: got {:04X} want {want:04X}", cpu.seg[idx]));
            }
        }
        let want_ip = reg_of(fr, "ip").unwrap_or(before.ip);
        if cpu.ip != want_ip {
            problems.push(format!("ip: got {:04X} want {want_ip:04X}", cpu.ip));
        }

        let want_flags = reg_of(fr, "flags").unwrap_or(before.flags) & flag_mask;
        let got_flags = cpu.flags & flag_mask;
        if got_flags != want_flags {
            problems.push(format!(
                "flags: got {got_flags:04X} want {want_flags:04X} (diff {:04X}, mask {flag_mask:04X})",
                got_flags ^ want_flags
            ));
        }

        // ---- compare memory ----
        for (&a, &want) in &want_mem {
            let got = bus.read8(a);
            if got != want {
                problems.push(format!("mem[{a:05X}]: got {got:02X} want {want:02X}"));
            }
        }

        if !problems.is_empty() {
            failures.push(Failure {
                name: t["name"].as_str().unwrap_or("?").to_string(),
                detail: format!("bytes {:02X?}: {}", bytes, problems.join("; ")),
            });
        }
    }

    (ran, failures)
}

/// Register indices, mirrored from the crate's internal encoding order.
mod x86_reg {
    pub const AX: usize = 0;
    pub const CX: usize = 1;
    pub const DX: usize = 2;
    pub const BX: usize = 3;
    pub const SP: usize = 4;
    pub const BP: usize = 5;
    pub const SI: usize = 6;
    pub const DI: usize = 7;
    pub const ES: usize = 0;
    pub const CS: usize = 1;
    pub const SS: usize = 2;
    pub const DS: usize = 3;
}

#[test]
fn conformance() {
    let dir = testdata_dir();
    if !dir.join("metadata.json").exists() {
        eprintln!(
            "SKIP: no CPU test vectors at {}.\n      Run ./tools/fetch-cpu-tests.sh first.",
            dir.display()
        );
        return;
    }

    let masks = FlagMasks::load(&dir);

    // X86_TEST_OPCODES=00,D0.4 narrows a run while chasing one bug.
    let filter: Option<Vec<String>> = std::env::var("X86_TEST_OPCODES")
        .ok()
        .map(|s| s.split(',').map(|x| x.trim().to_uppercase()).collect());

    let mut files: Vec<PathBuf> = std::fs::read_dir(&dir)
        .expect("read testdata dir")
        .filter_map(|e| e.ok())
        .map(|e| e.path())
        .filter(|p| p.to_string_lossy().ends_with(".json.gz"))
        .collect();
    files.sort();

    if let Some(want) = &filter {
        files.retain(|p| {
            let stem = p
                .file_name()
                .unwrap()
                .to_string_lossy()
                .replace(".json.gz", "")
                .to_uppercase();
            want.contains(&stem)
        });
    }

    assert!(
        !files.is_empty(),
        "no test files matched in {}",
        dir.display()
    );

    let mut total_ran = 0usize;
    let mut total_failed = 0usize;
    let mut bad_opcodes: Vec<(String, usize, usize, Vec<Failure>)> = Vec::new();

    for path in &files {
        let label = path
            .file_name()
            .unwrap()
            .to_string_lossy()
            .replace(".json.gz", "");
        let (ran, failures) = run_file(path, &masks);
        total_ran += ran;
        total_failed += failures.len();
        if !failures.is_empty() {
            bad_opcodes.push((label, ran, failures.len(), failures));
        }
    }

    if !bad_opcodes.is_empty() {
        // Rank by failure count: the opcode failing every case is a missing or
        // wrong implementation, while one failing a handful is an edge case.
        bad_opcodes.sort_by_key(|(_, _, n, _)| std::cmp::Reverse(*n));
        eprintln!("\n=== {} opcode files with failures ===", bad_opcodes.len());
        for (label, ran, nfail, failures) in &bad_opcodes {
            eprintln!("\n{label}: {nfail}/{ran} failed");
            for f in failures.iter().take(3) {
                eprintln!("    {}\n      {}", f.name, f.detail);
            }
        }
    }

    eprintln!(
        "\nconformance: {}/{} vectors passed across {} opcode files",
        total_ran - total_failed,
        total_ran,
        files.len()
    );
    assert_eq!(total_failed, 0, "{total_failed} conformance failures");
}
