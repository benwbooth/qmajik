//! Running the port in place of the original, and checking the two agree.
//!
//! Both implementations stay present and executable. The original is never
//! extracted or copied -- it is the loaded program itself -- so there is no
//! reference that can drift from the real thing. A hook is one entry in a
//! table; installing it makes the port run, removing it gives the original
//! back, and either can be chosen per function at runtime.
//!
//! Keeping both is what makes the check possible. In shadow mode the machine
//! runs the original to its return, records everything it changed, rewinds,
//! runs the port over the same state, and compares. That happens on whatever
//! the game actually does, not on inputs invented for a test.

use crate::machine::{Machine, PSP_SEGMENT};
use port::{PortId, PortedFunction};

/// The load image starts one paragraph block past the PSP.
pub const IMAGE_SEGMENT: u16 = PSP_SEGMENT + 0x10;

/// What the calling convention promises, and therefore what a port has to
/// reproduce.
///
/// Turbo C returns in AX, or DX:AX when the value is 32 bits wide, and leaves
/// SI, DI, BP and the segment registers as it found them. AX, BX, CX, DX and
/// the flags are scratch: a caller that read them would be relying on
/// something the convention does not offer. Comparing scratch registers would
/// therefore report differences that are not defects -- but the choice is
/// recorded here rather than buried, because it is exactly the sort of
/// narrowing that lets a wrong port look correct.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Returns {
    /// 16-bit value in AX.
    Word,
    /// 32-bit value in DX:AX.
    Long,
}

pub struct Hook {
    pub function: PortedFunction,
    pub returns: Returns,
}

fn returns_of(id: PortId) -> Returns {
    match id {
        PortId::LongMultiply => Returns::Long,
        PortId::Random => Returns::Word,
        PortId::PositionInBounds => Returns::Word,
    }
}

/// Where a ported function's entry point sits once the program is loaded.
pub fn entry_linear(function: &PortedFunction) -> u32 {
    x86::linear(IMAGE_SEGMENT, 0) + function.image_offset
}

/// How a shadowed call turned out.
#[derive(Clone, Debug)]
pub struct Comparison {
    pub name: &'static str,
    pub differences: Vec<String>,
    /// Instructions the original consumed. A port runs instantly, and the
    /// machine measures time in instructions, so this is what it has to be
    /// charged to keep the game's clock honest.
    pub original_instructions: u64,
}

impl Comparison {
    pub fn agreed(&self) -> bool {
        self.differences.is_empty()
    }
}

/// How far below the stack pointer to treat memory as scratch.
///
/// Anything below SP is dead: an interrupt may overwrite it at any moment, so
/// no program can rely on it surviving. The original pushes and pops registers
/// there during a call and leaves the pushed values behind; a port has no
/// reason to reproduce that litter, and comparing it would report differences
/// that are not defects.
const STACK_SCRATCH_BYTES: u32 = 4096;

/// Registers the convention requires a function to leave untouched.
const PRESERVED: [(&str, usize); 3] = [("si", 6), ("di", 7), ("bp", 5)];
const PRESERVED_SEGMENTS: [(&str, usize); 3] = [("ds", 3), ("ss", 2), ("es", 0)];

impl Machine {
    /// Look up whichever port, if any, replaces the code at the current
    /// instruction pointer.
    pub fn hook_here(&self) -> Option<Hook> {
        let at = x86::linear(self.cpu.seg[1], self.cpu.ip);
        port::PORTED
            .iter()
            .find(|f| entry_linear(f) == at)
            .map(|f| Hook {
                function: *f,
                returns: returns_of(f.id),
            })
    }

    /// Run the port in place of the original and return from the call.
    pub fn run_port(&mut self, hook: &Hook) {
        match hook.function.id {
            PortId::LongMultiply => {
                let a = ((self.cpu.gpr[2] as u32) << 16) | self.cpu.gpr[0] as u32;
                let b = ((self.cpu.gpr[1] as u32) << 16) | self.cpu.gpr[3] as u32;
                let result = port::turbo_c::long_multiply(a, b);
                self.cpu.gpr[0] = result as u16;
                self.cpu.gpr[2] = (result >> 16) as u16;
            }
            PortId::PositionInBounds => {
                let x = self.argument(0, hook.function.far) as i16;
                let y = self.argument(1, hook.function.far) as i16;
                self.cpu.gpr[0] = u16::from(port::map::position_in_bounds(x, y));
            }
            PortId::Random => {
                // The original reaches its seed through a fixed data segment,
                // which the linker relocated by the load address.
                let seed_at = x86::linear(IMAGE_SEGMENT.wrapping_add(0x5340), 0);
                let seed =
                    self.mem.read16(seed_at) as u32 | ((self.mem.read16(seed_at + 2) as u32) << 16);
                let (next, value) = port::turbo_c::next_random(seed);
                self.mem.write16(seed_at, next as u16);
                self.mem.write16(seed_at + 2, (next >> 16) as u16);
                self.cpu.gpr[0] = value;
                self.cpu.gpr[2] = (next >> 16) as u16;
            }
        }
        self.return_from_call(hook.function.far);
    }

    /// The call as it stands, for the log: name and arguments, in the terms
    /// the original function itself uses.
    pub fn describe_call(&self, hook: &Hook) -> String {
        let name = hook.function.name;
        match hook.function.id {
            PortId::LongMultiply => {
                let a = ((self.cpu.gpr[2] as u32) << 16) | self.cpu.gpr[0] as u32;
                let b = ((self.cpu.gpr[1] as u32) << 16) | self.cpu.gpr[3] as u32;
                format!("{name}({a}, {b})")
            }
            PortId::PositionInBounds => {
                let x = self.argument(0, hook.function.far) as i16;
                let y = self.argument(1, hook.function.far) as i16;
                format!("{name}(x={x}, y={y})")
            }
            PortId::Random => {
                let seed_at = x86::linear(IMAGE_SEGMENT.wrapping_add(0x5340), 0);
                let seed =
                    self.mem.read16(seed_at) as u32 | ((self.mem.read16(seed_at + 2) as u32) << 16);
                format!("{name}(seed={seed:08X})")
            }
        }
    }

    /// What the port returned, read back out of the registers the convention
    /// puts it in.
    pub fn describe_result(&self, hook: &Hook) -> String {
        match hook.function.id {
            PortId::LongMultiply => {
                let result = ((self.cpu.gpr[2] as u32) << 16) | self.cpu.gpr[0] as u32;
                format!("{result}")
            }
            PortId::PositionInBounds => {
                if self.cpu.gpr[0] == 0 {
                    "outside".into()
                } else {
                    "inside".into()
                }
            }
            PortId::Random => format!("{}", self.cpu.gpr[0]),
        }
    }

    /// A word argument, counted from the first.
    ///
    /// At the moment a hook fires the call has stacked only its return
    /// address, so the arguments begin just past it -- two bytes for a near
    /// call, four for a far one.
    fn argument(&self, index: u16, far: bool) -> u16 {
        let stacked = if far { 4 } else { 2 };
        let at = self.cpu.gpr[4].wrapping_add(stacked + index * 2);
        self.mem.read16(x86::linear(self.cpu.seg[2], at))
    }

    /// Pop the return address a call stacked, as the original's RET would.
    fn return_from_call(&mut self, far: bool) {
        let ss = self.cpu.seg[2];
        let sp = self.cpu.gpr[4];
        self.cpu.ip = self.mem.read16(x86::linear(ss, sp));
        if far {
            self.cpu.seg[1] = self.mem.read16(x86::linear(ss, sp.wrapping_add(2)));
            self.cpu.gpr[4] = sp.wrapping_add(4);
        } else {
            self.cpu.gpr[4] = sp.wrapping_add(2);
        }
    }

    /// Run the original to its return, recording what it changed.
    ///
    /// Returns false if it did not come back within the budget, which would
    /// mean the entry address is not the function we think it is.
    fn run_original_to_return(&mut self, far: bool, budget: u64) -> bool {
        let ss = self.cpu.seg[2];
        let sp = self.cpu.gpr[4];
        let return_ip = self.mem.read16(x86::linear(ss, sp));
        let return_cs = if far {
            self.mem.read16(x86::linear(ss, sp.wrapping_add(2)))
        } else {
            self.cpu.seg[1]
        };
        let settled_sp = sp.wrapping_add(if far { 4 } else { 2 });

        for _ in 0..budget {
            if self.step().is_some() {
                return false;
            }
            if self.cpu.ip == return_ip
                && self.cpu.seg[1] == return_cs
                && self.cpu.gpr[4] == settled_sp
            {
                return true;
            }
        }
        false
    }

    /// Execute one call both ways over the same starting state and compare.
    ///
    /// The machine is left as the port left it, so a run can continue
    /// afterwards with the ported implementation in charge.
    pub fn shadow_call(&mut self, hook: &Hook) -> Comparison {
        let mut differences = Vec::new();
        let entry_cpu = self.cpu.clone();

        // Both runs have to see the same moment in time, or the clock ticking
        // during the first one reads as the two disagreeing.
        let was_frozen = self.timer_frozen;
        self.timer_frozen = true;

        // The original has to run as the original, or the hook fires again on
        // the very function being checked.
        let was_running_original = self.running_original;
        self.running_original = true;
        let before = self.instructions;
        self.mem.begin_journal();
        let returned = self.run_original_to_return(hook.function.far, 200_000);
        let original_instructions = self.instructions - before;
        self.running_original = was_running_original;
        let original_cpu = self.cpu.clone();
        let original_writes = self.mem.take_journal();

        if !returned {
            differences.push("the original did not return within its budget".into());
        }
        if self.mem.touched_video {
            // Video writes do not go through the journal, so they cannot be
            // rewound. Saying so is better than comparing against a state that
            // was never restored.
            differences
                .push("the original wrote to display memory, which cannot be rewound".into());
        }

        // Rewind and hand the same state to the port.
        self.mem.rollback(&original_writes);
        self.cpu = entry_cpu;
        self.mem.begin_journal();
        self.run_port(hook);
        let port_cpu = self.cpu.clone();
        let port_writes = self.mem.take_journal();

        // Returned value.
        match hook.returns {
            Returns::Word => {
                if original_cpu.gpr[0] != port_cpu.gpr[0] {
                    differences.push(format!(
                        "ax: original {:04X}, port {:04X}",
                        original_cpu.gpr[0], port_cpu.gpr[0]
                    ));
                }
            }
            Returns::Long => {
                let original = ((original_cpu.gpr[2] as u32) << 16) | original_cpu.gpr[0] as u32;
                let ported = ((port_cpu.gpr[2] as u32) << 16) | port_cpu.gpr[0] as u32;
                if original != ported {
                    differences.push(format!("dx:ax: original {original:08X}, port {ported:08X}"));
                }
            }
        }

        // Registers the convention says survive the call.
        for (name, index) in PRESERVED {
            if original_cpu.gpr[index] != port_cpu.gpr[index] {
                differences.push(format!(
                    "{name}: original {:04X}, port {:04X}",
                    original_cpu.gpr[index], port_cpu.gpr[index]
                ));
            }
        }
        for (name, index) in PRESERVED_SEGMENTS {
            if original_cpu.seg[index] != port_cpu.seg[index] {
                differences.push(format!(
                    "{name}: original {:04X}, port {:04X}",
                    original_cpu.seg[index], port_cpu.seg[index]
                ));
            }
        }

        // Where it returned to.
        if original_cpu.ip != port_cpu.ip || original_cpu.seg[1] != port_cpu.seg[1] {
            differences.push(format!(
                "returned to original {:04X}:{:04X}, port {:04X}:{:04X}",
                original_cpu.seg[1], original_cpu.ip, port_cpu.seg[1], port_cpu.ip
            ));
        }
        if original_cpu.gpr[4] != port_cpu.gpr[4] {
            differences.push(format!(
                "sp: original {:04X}, port {:04X}",
                original_cpu.gpr[4], port_cpu.gpr[4]
            ));
        }

        // Everything each wrote to memory, which is where a port that gets the
        // answer right by luck but the side effects wrong gets caught.
        let live_stack = x86::linear(port_cpu.seg[2], port_cpu.gpr[4]);
        let dead_stack = live_stack.saturating_sub(STACK_SCRATCH_BYTES)..live_stack;
        let original_final = net_writes(&original_writes, &dead_stack);
        let port_final = net_writes(&port_writes, &dead_stack);
        for (at, value) in &original_final {
            match port_final.get(at) {
                Some(ported) if ported == value => {}
                Some(ported) => differences.push(format!(
                    "memory {at:05X}: original wrote {value:02X}, port wrote {ported:02X}"
                )),
                None => differences.push(format!(
                    "memory {at:05X}: original wrote {value:02X}, port left it alone"
                )),
            }
        }
        for at in port_final.keys() {
            if !original_final.contains_key(at) {
                differences.push(format!(
                    "memory {at:05X}: port wrote where the original did not"
                ));
            }
        }

        self.timer_frozen = was_frozen;

        Comparison {
            name: hook.function.name,
            differences,
            original_instructions,
        }
    }
}

/// Reduce a write journal to the value each address ended up holding, ignoring
/// addresses a call wrote and then restored.
fn net_writes(
    journal: &[(u32, u8, u8)],
    dead_stack: &std::ops::Range<u32>,
) -> std::collections::BTreeMap<u32, u8> {
    let mut first_old: std::collections::BTreeMap<u32, u8> = Default::default();
    let mut last_new: std::collections::BTreeMap<u32, u8> = Default::default();
    for (at, old, new) in journal {
        first_old.entry(*at).or_insert(*old);
        last_new.insert(*at, *new);
    }
    last_new
        .into_iter()
        .filter(|(at, new)| first_old.get(at) != Some(new))
        .filter(|(at, _)| !dead_stack.contains(at))
        .collect()
}
