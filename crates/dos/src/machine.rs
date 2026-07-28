//! The PC the game believes it is running on.
//!
//! Interrupts are shimmed by pointing every vector at a synthetic segment and
//! noticing when execution lands there. That is deliberately not the same as
//! intercepting the `INT` instruction: a program is free to install its own
//! handler, and when it does, the vector stops pointing at our segment and the
//! program's own code runs instead — exactly as on real hardware. Turbo C's
//! startup does install handlers, so shortcutting this would diverge early.

use crate::memory::{Memory, CONVENTIONAL_TOP_SEGMENT};
use crate::mz;
use x86::Cpu;

/// Segment the interrupt vectors point at. Nothing is executed here: reaching
/// it is the signal to run a Rust handler instead. It sits in the ROM BIOS
/// region, where a real machine's handlers also live.
pub const SHIM_SEGMENT: u16 = 0xF000;

/// Where the program's PSP goes. Real DOS puts it just past its own resident
/// portion; the exact value only matters in that it must leave room below for
/// the interrupt table and BIOS data area.
pub const PSP_SEGMENT: u16 = 0x0800;

/// The environment block, immediately below the PSP.
const ENV_SEGMENT: u16 = 0x0700;

const BDA_SEGMENT: u16 = 0x0040;

/// Why the machine stopped.
#[derive(Debug)]
pub enum Stop {
    /// The program called INT 21h/4Ch or INT 20h.
    Exited(u8),
    /// An instruction the interpreter does not implement.
    Cpu(x86::StepError),
    /// A DOS or BIOS call we have not written yet. This is the expected way to
    /// discover what the game actually needs, so it carries enough context to
    /// go and look the call up.
    UnimplementedCall {
        vector: u8,
        ax: u16,
        bx: u16,
        cx: u16,
        dx: u16,
        caller: String,
    },
    /// Ran past the instruction budget without finishing.
    Budget,
    /// The program asked for a keystroke and the script had none left.
    OutOfInput,
}

impl std::fmt::Display for Stop {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            Stop::Exited(code) => write!(f, "program exited with code {code}"),
            Stop::Cpu(e) => write!(f, "{e}"),
            Stop::UnimplementedCall {
                vector,
                ax,
                bx,
                cx,
                dx,
                caller,
            } => write!(
                f,
                "unimplemented INT {vector:02X}h AH={:02X} \
                 (AX={ax:04X} BX={bx:04X} CX={cx:04X} DX={dx:04X}) called from {caller}",
                ax >> 8
            ),
            Stop::Budget => write!(f, "instruction budget exhausted"),
            Stop::OutOfInput => write!(f, "waiting for a keystroke, but the input script is empty"),
        }
    }
}

pub struct Machine {
    pub cpu: Cpu,
    pub mem: Memory,
    pub dos: crate::dosapi::Dos,
    /// Scripted keystrokes, as BIOS scan-code/ASCII words. Keyboard input is
    /// a script rather than a device so that a run can be replayed exactly.
    pub keyboard: std::collections::VecDeque<u16>,
    pub video_mode: u8,
    /// Palette and DAC programming, recorded because it decides what the
    /// captured framebuffer actually looks like.
    pub palette_calls: Vec<(u16, u16)>,
    /// Instructions retired. Also the clock: the timer tick is derived from
    /// this so a run is reproducible regardless of how fast the host is.
    pub instructions: u64,
}

impl Machine {
    /// Load an MZ executable and bring the machine up to its entry point.
    pub fn boot(exe: &[u8], game_root: std::path::PathBuf) -> Result<Machine, mz::MzError> {
        let image_segment = PSP_SEGMENT + 0x10;
        let loaded = mz::load(exe, image_segment)?;

        let mut mem = Memory::new();
        let mut cpu = Cpu::new();

        mem.write_bytes(x86::linear(image_segment, 0), &loaded.image);

        install_interrupt_table(&mut mem);
        install_bios_data_area(&mut mem);
        install_environment(&mut mem);
        install_psp(&mut mem);

        cpu.seg[x86_seg::CS] = loaded.cs;
        cpu.ip = loaded.ip;
        cpu.seg[x86_seg::SS] = loaded.ss;
        cpu.gpr[x86_reg::SP] = loaded.sp;
        // DOS hands a program DS and ES pointing at its PSP.
        cpu.seg[x86_seg::DS] = PSP_SEGMENT;
        cpu.seg[x86_seg::ES] = PSP_SEGMENT;
        // AL/AH report whether the drive letters in the FCBs were valid.
        cpu.gpr[x86_reg::AX] = 0;

        let dos = crate::dosapi::Dos::new(
            game_root,
            // The heap starts just past the loaded image; Turbo C's startup
            // immediately resizes this to suit itself.
            image_segment + (loaded.image.len() / 16 + 1) as u16,
            CONVENTIONAL_TOP_SEGMENT,
        );

        Ok(Machine {
            cpu,
            mem,
            dos,
            keyboard: std::collections::VecDeque::new(),
            video_mode: 0x03,
            palette_calls: Vec::new(),
            instructions: 0,
        })
    }

    /// Where execution currently is, for error messages.
    pub fn location(&self) -> String {
        format!("{:04X}:{:04X}", self.cpu.seg[x86_seg::CS], self.cpu.ip)
    }

    /// Run until the machine stops for some reason.
    pub fn run(&mut self, budget: u64) -> Stop {
        for _ in 0..budget {
            if let Some(stop) = self.step() {
                return stop;
            }
        }
        Stop::Budget
    }

    /// Execute one instruction, or service a pending shimmed interrupt.
    pub fn step(&mut self) -> Option<Stop> {
        // Landing in the shim segment means an INT vectored to a handler we
        // are meant to provide. Nothing was executed there; the address is
        // purely a signal, and its offset carries the vector number.
        if self.cpu.seg[x86_seg::CS] == SHIM_SEGMENT {
            let vector = self.cpu.ip as u8;
            return self.service(vector);
        }

        self.instructions += 1;
        match self.cpu.step(&mut self.mem) {
            Ok(()) => None,
            Err(e) => Some(Stop::Cpu(e)),
        }
    }

    /// Return from a shimmed interrupt, restoring the flags the INT stacked.
    fn iret(&mut self) {
        let ip = self.pop();
        let cs = self.pop();
        let flags = self.pop();
        self.cpu.ip = ip;
        self.cpu.seg[x86_seg::CS] = cs;
        self.cpu.flags = x86::normalize_flags(flags);
    }

    fn pop(&mut self) -> u16 {
        let sp = self.cpu.gpr[x86_reg::SP];
        let at = x86::linear(self.cpu.seg[x86_seg::SS], sp);
        let v = self.mem.read16(at);
        self.cpu.gpr[x86_reg::SP] = sp.wrapping_add(2);
        v
    }

    /// The return address an interrupt stacked, so an unimplemented call can
    /// say where in the program it came from.
    fn caller(&mut self) -> String {
        let sp = self.cpu.gpr[x86_reg::SP];
        let ss = self.cpu.seg[x86_seg::SS];
        let ip = self.mem.read16(x86::linear(ss, sp));
        let cs = self.mem.read16(x86::linear(ss, sp.wrapping_add(2)));
        format!("{cs:04X}:{ip:04X}")
    }

    fn service(&mut self, vector: u8) -> Option<Stop> {
        match vector {
            0x20 => return Some(Stop::Exited(0)),
            0x21 => return self.int21(),
            0x10 => return self.int10(),
            0x11 => {
                // Equipment list, straight from where the BIOS keeps it.
                let equipment = self.mem.read16(x86::linear(BDA_SEGMENT, 0x10));
                self.set_ax(equipment);
            }
            0x12 => {
                let kb = self.mem.read16(x86::linear(BDA_SEGMENT, 0x13));
                self.set_ax(kb);
            }
            0x16 => return self.int16(),
            0x1A => return self.int1a(),
            // The timer and keyboard hardware interrupts. A program that
            // chains them will have replaced the vector, so reaching our shim
            // means nobody is listening.
            0x08 | 0x09 | 0x1C => {}
            _ => return Some(self.unimplemented(vector)),
        }
        self.iret();
        None
    }

    /// The BIOS tick counter, derived from instructions rather than wall time.
    ///
    /// The game seeds its generator from this, so it decides the shape of a
    /// whole run — it has to be a function of execution, or replaying a
    /// recorded session would produce a different game.
    ///
    /// A 4.77 MHz 8088 averages roughly ten cycles an instruction, and the
    /// timer ticks 18.2 times a second, which lands near 26,000 instructions
    /// per tick.
    fn ticks(&self) -> u32 {
        const INSTRUCTIONS_PER_TICK: u64 = 26_000;
        (self.instructions / INSTRUCTIONS_PER_TICK) as u32
    }

    fn int1a(&mut self) -> Option<Stop> {
        match self.ah() {
            // Read the tick count.
            0x00 => {
                let ticks = self.ticks();
                self.cpu.gpr[x86_reg::CX] = (ticks >> 16) as u16;
                self.cpu.gpr[x86_reg::DX] = ticks as u16;
                // AL is the "past midnight" flag; a run never lasts that long.
                self.set_ax(self.ax() & 0xFF00);
            }
            // Read the real-time clock, in BCD.
            0x02 => {
                let c = &self.dos.clock;
                self.cpu.gpr[x86_reg::CX] = ((bcd(c.hour) as u16) << 8) | bcd(c.minute) as u16;
                self.cpu.gpr[x86_reg::DX] = (bcd(c.second) as u16) << 8;
                self.set_result(Ok(()));
            }
            _ => return Some(self.unimplemented(0x1A)),
        }
        self.iret();
        None
    }

    fn int16(&mut self) -> Option<Stop> {
        match self.ah() {
            // Wait for a key, or peek at one.
            0x00 | 0x10 => match self.keyboard.pop_front() {
                Some(key) => self.set_ax(key),
                None => {
                    // Nothing scripted left. Stopping is the honest outcome:
                    // spinning would look like a hang, and inventing a
                    // keystroke would corrupt the run.
                    return Some(Stop::OutOfInput);
                }
            },
            // Is a key available? Zero flag set means no.
            0x01 | 0x11 => {
                let peek = self.keyboard.front().copied();
                let stacked = self.cpu.gpr[x86_reg::SP].wrapping_add(4);
                let at = x86::linear(self.cpu.seg[x86_seg::SS], stacked);
                let mut flags = self.mem.read16(at);
                match peek {
                    Some(key) => {
                        self.set_ax(key);
                        flags &= !x86::ZF;
                    }
                    None => flags |= x86::ZF,
                }
                self.mem.write16(at, flags);
            }
            // Shift-key state; nothing is ever held down.
            0x02 => self.set_ax(self.ax() & 0xFF00),
            _ => return Some(self.unimplemented(0x16)),
        }
        self.iret();
        None
    }

    fn int10(&mut self) -> Option<Stop> {
        match self.ah() {
            // Set video mode.
            0x00 => {
                let mode = self.al();
                self.video_mode = mode;
                self.mem.ram[x86::linear(BDA_SEGMENT, 0x49) as usize] = mode;
            }
            // Set cursor position / shape, select page: nothing to model while
            // the game is in graphics mode.
            0x01 | 0x02 | 0x05 => {}
            // Read cursor position.
            0x03 => {
                self.cpu.gpr[x86_reg::CX] = 0x0607;
                self.cpu.gpr[x86_reg::DX] = 0;
            }
            // Get current mode.
            0x0F => {
                let columns = self.mem.read16(x86::linear(BDA_SEGMENT, 0x4A));
                self.set_ax(((columns as u16) << 8) | self.video_mode as u16);
                self.cpu.gpr[x86_reg::BX] = 0;
            }
            // Palette and DAC services. The values matter to what is on
            // screen, so they are recorded rather than dropped.
            0x0B | 0x10 => {
                self.palette_calls
                    .push((self.ax(), self.cpu.gpr[x86_reg::BX]));
            }
            _ => return Some(self.unimplemented(0x10)),
        }
        self.iret();
        None
    }

    fn unimplemented(&mut self, vector: u8) -> Stop {
        let caller = self.caller();
        Stop::UnimplementedCall {
            vector,
            ax: self.cpu.gpr[x86_reg::AX],
            bx: self.cpu.gpr[x86_reg::BX],
            cx: self.cpu.gpr[x86_reg::CX],
            dx: self.cpu.gpr[x86_reg::DX],
            caller,
        }
    }

    // ---- register and flag helpers for the service routines ---------------

    fn ax(&self) -> u16 {
        self.cpu.gpr[x86_reg::AX]
    }

    fn ah(&self) -> u8 {
        (self.cpu.gpr[x86_reg::AX] >> 8) as u8
    }

    fn al(&self) -> u8 {
        self.cpu.gpr[x86_reg::AX] as u8
    }

    fn set_ax(&mut self, v: u16) {
        self.cpu.gpr[x86_reg::AX] = v;
    }

    /// Report success or failure the way DOS does: carry clear on success,
    /// carry set with the error code in AX on failure.
    ///
    /// The flags live on the stack at this point, stacked by the INT, so they
    /// have to be edited there — changing the live register would be undone by
    /// the IRET.
    fn set_result(&mut self, outcome: Result<(), u16>) {
        let stacked_flags = self.cpu.gpr[x86_reg::SP].wrapping_add(4);
        let at = x86::linear(self.cpu.seg[x86_seg::SS], stacked_flags);
        let mut flags = self.mem.read16(at);
        match outcome {
            Ok(()) => flags &= !x86::CF,
            Err(code) => {
                flags |= x86::CF;
                self.set_ax(code);
            }
        }
        self.mem.write16(at, flags);
    }

    fn int21(&mut self) -> Option<Stop> {
        match self.ah() {
            // Get DOS version.
            0x30 => {
                let (major, minor) = crate::dosapi::Dos::version();
                self.set_ax(((minor as u16) << 8) | major as u16);
                // BH is the OEM number; BL:CX an OEM serial nobody checks.
                self.cpu.gpr[x86_reg::BX] = 0xFF00;
                self.cpu.gpr[x86_reg::CX] = 0;
            }

            // Set interrupt vector from DS:DX.
            0x25 => {
                let vector = self.al() as u32;
                let off = self.cpu.gpr[x86_reg::DX];
                let seg = self.cpu.seg[x86_seg::DS];
                self.mem.write16(vector * 4, off);
                self.mem.write16(vector * 4 + 2, seg);
            }

            // Get interrupt vector into ES:BX.
            0x35 => {
                let vector = self.al() as u32;
                let off = self.mem.read16(vector * 4);
                let seg = self.mem.read16(vector * 4 + 2);
                self.cpu.gpr[x86_reg::BX] = off;
                self.cpu.seg[x86_seg::ES] = seg;
            }

            // Allocate BX paragraphs.
            0x48 => {
                let want = self.cpu.gpr[x86_reg::BX];
                match self.dos.allocate(want) {
                    Ok(seg) => {
                        self.set_ax(seg);
                        self.set_result(Ok(()));
                    }
                    Err(available) => {
                        // DOS reports the largest block that would have fit,
                        // which is how a program discovers the heap size.
                        self.cpu.gpr[x86_reg::BX] = available;
                        self.set_result(Err(crate::dosapi::ERR_INSUFFICIENT_MEMORY));
                    }
                }
            }

            // Free a block. The bump allocator has nothing to do, and the game
            // never depends on reuse.
            0x49 => self.set_result(Ok(())),

            // Resize the block at ES to BX paragraphs. Turbo C's startup uses
            // this to give back everything above its own image, which is what
            // establishes where the heap begins.
            0x4A => {
                let block = self.cpu.seg[x86_seg::ES];
                let want = self.cpu.gpr[x86_reg::BX];
                let end = block.wrapping_add(want);
                if end <= self.dos.top_segment {
                    self.dos.next_free_segment = end;
                    self.set_result(Ok(()));
                } else {
                    self.cpu.gpr[x86_reg::BX] = self.dos.top_segment.saturating_sub(block);
                    self.set_result(Err(crate::dosapi::ERR_INSUFFICIENT_MEMORY));
                }
            }

            // Current default drive, as a zero-based index. C:.
            0x19 => self.set_ax((self.ax() & 0xFF00) | 2),

            // Get time / get date, both from the fixed clock.
            0x2C => {
                let c = &self.dos.clock;
                self.cpu.gpr[x86_reg::CX] = ((c.hour as u16) << 8) | c.minute as u16;
                self.cpu.gpr[x86_reg::DX] = ((c.second as u16) << 8) | c.hundredths as u16;
            }
            0x2A => {
                let c = &self.dos.clock;
                self.cpu.gpr[x86_reg::CX] = c.year;
                self.cpu.gpr[x86_reg::DX] = ((c.month as u16) << 8) | c.day as u16;
                // Day of the week; 1991-06-15 was a Saturday.
                self.set_ax((self.ax() & 0xFF00) | 6);
            }

            // Open an existing file named at DS:DX.
            0x3D => {
                let name = self.dos_string();
                let writable = self.al() & 3 != 0;
                match self.dos.open(&name, writable) {
                    Ok(handle) => {
                        self.set_ax(handle);
                        self.set_result(Ok(()));
                    }
                    Err(code) => self.set_result(Err(code)),
                }
            }

            // Create or truncate.
            0x3C => {
                let name = self.dos_string();
                let handle = self.dos.create(&name);
                self.set_ax(handle);
                self.set_result(Ok(()));
            }

            // Close.
            0x3E => {
                let handle = self.cpu.gpr[x86_reg::BX];
                let outcome = self.dos.close(handle);
                self.set_result(outcome);
            }

            // Read CX bytes into DS:DX.
            0x3F => {
                let handle = self.cpu.gpr[x86_reg::BX];
                let want = self.cpu.gpr[x86_reg::CX] as usize;
                let dest = x86::linear(self.cpu.seg[x86_seg::DS], self.cpu.gpr[x86_reg::DX]);
                match self.dos.file_mut(handle) {
                    Ok(file) => {
                        let start = file.position.min(file.data.len());
                        let end = (start + want).min(file.data.len());
                        let chunk = file.data[start..end].to_vec();
                        file.position = end;
                        self.mem.write_bytes(dest, &chunk);
                        self.set_ax(chunk.len() as u16);
                        self.set_result(Ok(()));
                    }
                    Err(code) => self.set_result(Err(code)),
                }
            }

            // Write CX bytes from DS:DX. Handles 1 and 2 are the console.
            0x40 => {
                let handle = self.cpu.gpr[x86_reg::BX];
                let count = self.cpu.gpr[x86_reg::CX] as usize;
                let from = x86::linear(self.cpu.seg[x86_seg::DS], self.cpu.gpr[x86_reg::DX]);
                let bytes: Vec<u8> = self.mem.ram
                    [from as usize..(from as usize + count).min(self.mem.ram.len())]
                    .to_vec();
                if handle == 1 || handle == 2 {
                    self.dos.console.extend_from_slice(&bytes);
                    self.set_ax(bytes.len() as u16);
                    self.set_result(Ok(()));
                } else {
                    match self.dos.file_mut(handle) {
                        Ok(file) => {
                            let at = file.position;
                            if file.data.len() < at + bytes.len() {
                                file.data.resize(at + bytes.len(), 0);
                            }
                            file.data[at..at + bytes.len()].copy_from_slice(&bytes);
                            file.position += bytes.len();
                            self.set_ax(bytes.len() as u16);
                            self.set_result(Ok(()));
                        }
                        Err(code) => self.set_result(Err(code)),
                    }
                }
            }

            // Seek: CX:DX is the offset, AL selects the origin.
            0x42 => {
                let handle = self.cpu.gpr[x86_reg::BX];
                let offset =
                    ((self.cpu.gpr[x86_reg::CX] as i32) << 16) | self.cpu.gpr[x86_reg::DX] as i32;
                let whence = self.al();
                match self.dos.file_mut(handle) {
                    Ok(file) => {
                        let base = match whence {
                            0 => 0i64,
                            1 => file.position as i64,
                            _ => file.data.len() as i64,
                        };
                        let at = (base + offset as i64).clamp(0, file.data.len() as i64) as usize;
                        file.position = at;
                        self.cpu.gpr[x86_reg::AX] = at as u16;
                        self.cpu.gpr[x86_reg::DX] = (at >> 16) as u16;
                        self.set_result(Ok(()));
                    }
                    Err(code) => self.set_result(Err(code)),
                }
            }

            // Terminate with the code in AL.
            0x4C => return Some(Stop::Exited(self.al())),

            _ => return Some(self.unimplemented(0x21)),
        }

        self.iret();
        None
    }

    /// The NUL-terminated path at DS:DX that most file calls take.
    fn dos_string(&self) -> String {
        let at = x86::linear(self.cpu.seg[x86_seg::DS], self.cpu.gpr[x86_reg::DX]);
        crate::dosapi::read_cstr(&self.mem.ram, at, 128)
    }
}

/// Point every vector at our shim segment, with the vector number as offset so
/// the handler can tell which one it is.
fn install_interrupt_table(mem: &mut Memory) {
    for vector in 0u32..256 {
        mem.write16(vector * 4, vector as u16);
        mem.write16(vector * 4 + 2, SHIM_SEGMENT);
    }
}

fn install_bios_data_area(mem: &mut Memory) {
    let base = x86::linear(BDA_SEGMENT, 0);
    // Equipment word: 80x25 colour, one diskette. Bit 1 clear says no 8087,
    // which matches a binary that never links floating point.
    mem.write16(base + 0x10, 0b0000_0000_0010_0001);
    // Conventional memory in KB.
    mem.write16(base + 0x13, 640);
    // Keyboard buffer occupies 40:1E..40:3D; head and tail start empty.
    mem.write16(base + 0x1A, 0x001E);
    mem.write16(base + 0x1C, 0x001E);
    // Active video mode and geometry, as INT 10h AH=00 mode 3 would leave it.
    mem.ram[(base + 0x49) as usize] = 0x03;
    mem.write16(base + 0x4A, 80);
}

fn install_environment(mem: &mut Memory) {
    // A minimal environment followed by the program path, which is what Turbo
    // C's startup reads to populate `_argv[0]`.
    let mut block: Vec<u8> = Vec::new();
    block.extend_from_slice(b"PATH=C:\\\0");
    block.extend_from_slice(b"COMSPEC=C:\\COMMAND.COM\0");
    block.push(0); // end of the environment strings
    block.extend_from_slice(&1u16.to_le_bytes()); // one trailing string follows
    block.extend_from_slice(b"C:\\QMAJIK\\MAJIK.EXE\0");
    mem.write_bytes(x86::linear(ENV_SEGMENT, 0), &block);
}

fn install_psp(mem: &mut Memory) {
    let base = x86::linear(PSP_SEGMENT, 0);
    // INT 20h, the classic exit path a program can far-return into.
    mem.ram[base as usize] = 0xCD;
    mem.ram[base as usize + 1] = 0x20;
    // First paragraph past this program's allocation. Turbo C's startup reads
    // this to size the heap, so it decides how much memory the game thinks it
    // has.
    mem.write16(base + 0x02, CONVENTIONAL_TOP_SEGMENT);
    mem.write16(base + 0x2C, ENV_SEGMENT);
    // The DOS function dispatcher a program can far-call at PSP:0050.
    mem.ram[base as usize + 0x50] = 0xCD;
    mem.ram[base as usize + 0x51] = 0x21;
    mem.ram[base as usize + 0x52] = 0xCB;
    // Empty command tail, terminated the way COMMAND.COM leaves it.
    mem.ram[base as usize + 0x80] = 0;
    mem.ram[base as usize + 0x81] = 0x0D;
}

/// Pack a value below 100 as two binary-coded decimal digits, the way the
/// real-time clock reports every field.
fn bcd(v: u8) -> u8 {
    ((v / 10) << 4) | (v % 10)
}

/// Register indices, mirroring the interpreter's encoding order.
mod x86_reg {
    pub const AX: usize = 0;
    pub const BX: usize = 3;
    pub const CX: usize = 1;
    pub const DX: usize = 2;
    pub const SP: usize = 4;
}

mod x86_seg {
    pub const ES: usize = 0;
    pub const CS: usize = 1;
    pub const SS: usize = 2;
    pub const DS: usize = 3;
}
