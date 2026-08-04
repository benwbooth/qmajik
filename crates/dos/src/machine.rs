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
/// Where Turbo C's `delay` lives once the program is loaded: its true segment
/// (46D8 at link time, relocated by the image base) and entry offset. Boot
/// calls it once with one millisecond so its self-calibration runs before any
/// port can distort the measurement.
const DELAY_SEGMENT: u16 = PSP_SEGMENT + 0x10 + 0x3EC8;
const DELAY_OFFSET: u16 = 0x0002;

/// Instructions between timer ticks on the machine being imitated.
///
/// A 4.77 MHz 8088 averages roughly ten cycles an instruction and the timer
/// fires 18.2 times a second, which lands near here.
///
/// Running the interpreter faster than a real 8088 has to scale this with it,
/// or the clock speeds up too and every timed effect -- sound durations, the
/// blinking tile, magic animations -- runs short. See `Machine::instructions_per_tick`.
pub const INSTRUCTIONS_PER_TICK: u64 = 26_000;

/// Text rows in the 80x25 modes the game starts in.
/// The BIOS keyboard ring buffer, as offsets within the BIOS data area.
const KEYBOARD_BUFFER_START: u16 = 0x1E;
const KEYBOARD_BUFFER_END: u16 = 0x3E;

const TEXT_ROWS: u16 = 25;
const TEXT_COLUMNS: u16 = 80;
/// Colour text pages live here; monochrome would be B000.
const TEXT_BUFFER_SEGMENT: u16 = 0xB800;
/// Where a real BIOS keeps its 8x8 character generator. Nothing reads the
/// bitmaps yet -- see the AH=11h handler.
/// Where a PC BIOS keeps its 8x8 character generator.
///
/// This is not merely where we choose to answer AH=11h from: the game reads
/// glyphs out of the ROM area directly, without asking, so the bitmaps must be
/// at the address hardware would have put them.
const FONT_TABLE_OFFSET: u16 = 0xFA6E;

/// How much to say about ported calls while they happen.
///
/// Seeing the ports run matters: a port that is present but never reached
/// looks exactly like a port that works. The counts are always kept; this
/// only decides what gets printed as the game plays.
#[derive(Clone, Copy, PartialEq, Eq, Debug, Default)]
pub enum PortLog {
    /// Print nothing during play. The end-of-run tally still appears.
    #[default]
    Off,
    /// One line per call, with arguments and result. Capped per function,
    /// because the hot ones run hundreds of thousands of times a minute and
    /// logging every one would both drown the output and slow the game.
    Calls,
}

/// How many calls to each ported function get logged in full before the log
/// falls back to counting them.
pub const PORT_LOG_LIMIT: usize = 20;

/// What to do where a ported function replaces the original.
#[derive(Clone, Copy, PartialEq, Eq, Debug, Default)]
pub enum PortMode {
    /// Ignore the ports entirely and run the original throughout. This is the
    /// baseline every other mode is judged against.
    Emulate,
    /// Run the port. This is the point of the exercise.
    #[default]
    Port,
    /// Run both over the same state and compare, keeping the port's result.
    /// Slow, because every ported call is executed twice.
    Verify,
}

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
    /// Blocked on INT 16h with an empty keyboard buffer. The machine can be
    /// resumed by queueing a key; nothing has been consumed.
    WaitingForKey,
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
            Stop::WaitingForKey => write!(f, "waiting for a keystroke"),
        }
    }
}

pub struct Machine {
    pub cpu: Cpu,
    pub mem: Memory,
    pub dos: crate::dosapi::Dos,
    pub video_mode: u8,
    pub cursor_row: u8,
    pub cursor_column: u8,
    /// Where DOS would deliver directory-search results.
    disk_transfer_address: (u16, u16),
    /// Palette and DAC programming, recorded because it decides what the
    /// captured framebuffer actually looks like.
    pub palette_calls: Vec<(u16, u16)>,
    /// Instructions retired. Also the clock: the timer tick is derived from
    /// this so a run is reproducible regardless of how fast the host is.
    pub instructions: u64,
    /// Instructions left before the next timer tick.
    until_next_tick: u64,
    /// Instructions the machine charges for one timer tick.
    ///
    /// Deriving the clock from the instruction count keeps a run reproducible
    /// on any host, but it ties the two rates together: execute instructions
    /// faster and the clock runs fast as well. A driver that runs the CPU
    /// quicker than a real 8088 -- to stop a turn-based game feeling sluggish
    /// -- raises this by the same factor, which keeps the timer at its real
    /// 18.2 Hz while the game still thinks and draws quickly.
    pub instructions_per_tick: u64,
    /// Whether ported functions run, and whether they are checked.
    pub port_mode: PortMode,
    pub port_log: PortLog,
    /// If set, only these ports are installed; the rest run as the original.
    ///
    /// A port that breaks the game breaks it wherever the game happens to be,
    /// which is rarely where the fault is. Being able to install one at a time
    /// turns "something regressed" into "this function regressed it".
    pub port_filter: Option<std::collections::BTreeSet<&'static str>>,
    /// Ported calls made, by function name.
    pub ported_calls: std::collections::BTreeMap<&'static str, usize>,
    /// Instructions the originals consumed, by function name, measured while
    /// verifying. What a port has to be charged so the clock stays honest.
    pub instruction_cost: std::collections::BTreeMap<&'static str, u64>,
    /// Divergences seen in Verify mode. Empty is the only acceptable state.
    pub divergences: Vec<crate::hooks::Comparison>,
    /// Set while the original is being run for comparison.
    ///
    /// Without this the machine would dispatch the hook again the moment it
    /// re-entered the function it is in the middle of checking, and recurse
    /// until the stack ran out -- which is exactly what it did.
    pub(crate) running_original: bool,
    /// Hold the clock still.
    ///
    /// Comparing two implementations of a call means executing one of them
    /// twice over, which would otherwise let the timer advance during the
    /// measurement and show up as the two disagreeing about the BIOS tick
    /// counter. Freezing it puts both runs at the same instant.
    pub timer_frozen: bool,
    /// The exact instruction price the port just declared for the path it
    /// took, when it declared one. Consumed by the step that ran it.
    pub last_port_cost: Option<u64>,
    /// Per-hook scratch a port keeps between waiting re-entries.
    ///
    /// An interactive port -- one that consumes several keys, or acts and
    /// then waits -- is re-entered from the top on every key, and without
    /// somewhere to stand it would repeat its side effects and re-roll its
    /// dice. This is that somewhere: words the port itself writes, keyed by
    /// the hook's image offset, empty on first entry and cleared by the port
    /// when its work completes.
    pub port_scratch: std::collections::BTreeMap<u32, Vec<u16>>,
    /// Force every `srand` call to seed with this value.
    ///
    /// The game seeds itself from the clock, and the clock is the instruction
    /// counter -- so two machines whose ported calls are charged slightly
    /// different costs read the tick on different sides of a boundary and draw
    /// different dungeons, burying a port's real behaviour under an avalanche
    /// of honestly-diverged randomness. Verification harnesses pin both
    /// machines to the same seed; play leaves this unset.
    pub pinned_seed: Option<u16>,
}

impl Machine {
    /// Load an MZ executable and bring the machine up to its entry point.
    pub fn boot(exe: &[u8], game_root: std::path::PathBuf) -> Result<Machine, mz::MzError> {
        let image_segment = PSP_SEGMENT + 0x10;
        let loaded = mz::load(exe, image_segment)?;

        let mut mem = Memory::new();
        let mut cpu = Cpu::new();

        mem.write_bytes(x86::linear(image_segment, 0), &loaded.image);

        install_rom_font(&mut mem);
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

        // The program's header asks for all available memory, so DOS hands it
        // everything from its PSP upwards. Turbo C's startup immediately gives
        // most of it back, and the heap then grows into that space.
        let dos = crate::dosapi::Dos::new(
            game_root,
            crate::dosapi::Block {
                segment: PSP_SEGMENT,
                paragraphs: CONVENTIONAL_TOP_SEGMENT - PSP_SEGMENT,
            },
            CONVENTIONAL_TOP_SEGMENT,
        );

        let mut machine = Machine {
            cpu,
            mem,
            dos,
            video_mode: 0x03,
            cursor_row: 0,
            cursor_column: 0,
            disk_transfer_address: (PSP_SEGMENT, 0x80),
            palette_calls: Vec::new(),
            instructions: 0,
            until_next_tick: INSTRUCTIONS_PER_TICK,
            instructions_per_tick: INSTRUCTIONS_PER_TICK,
            timer_frozen: false,
            port_mode: PortMode::default(),
            port_log: PortLog::default(),
            port_filter: None,
            ported_calls: Default::default(),
            instruction_cost: Default::default(),
            divergences: Vec::new(),
            running_original: false,
            last_port_cost: None,
            port_scratch: Default::default(),
            pinned_seed: None,
        };

        // Calibrate delay() before anything else runs. Its first call measures
        // loops-per-tick, and mid-game that measurement is contended -- work
        // interleaves with the spin, and a ported nested call that charges its
        // time in one step distorts the count the pure-emulated machine gets.
        // Measured at boot, with nothing else running, every machine computes
        // the same figure, so the game's own first call takes the calibrated
        // path everywhere and the measurement stops being a moving part. The
        // work happens at a different moment than the original's; the value
        // is deterministic where the original's varied with the machine.
        let sp = machine.cpu.gpr[x86_reg::SP].wrapping_sub(2);
        machine.cpu.gpr[x86_reg::SP] = sp;
        machine
            .mem
            .write16(x86::linear(machine.cpu.seg[x86_seg::SS], sp), 1);
        machine.call_far(DELAY_SEGMENT, DELAY_OFFSET);
        machine.cpu.gpr[x86_reg::SP] = machine.cpu.gpr[x86_reg::SP].wrapping_add(2);

        Ok(machine)
    }

    /// Where execution currently is, for error messages.
    pub fn location(&self) -> String {
        format!("{:04X}:{:04X}", self.cpu.seg[x86_seg::CS], self.cpu.ip)
    }

    /// Run until the machine stops for some reason.
    pub fn run(&mut self, budget: u64) -> Stop {
        // Budgeted on instructions retired, not on steps taken. A step that
        // fires a hook retires everything the port does -- nested calls, spins,
        // the charged cost -- and counting it as one step let the driver run a
        // ported call thousands of times in the space the original filled once.
        // The title music was the proof: a busy-loop playing an effect per
        // iteration replayed it a million times between keys, because each
        // ported effect cost the budget a single step.
        let until = self.instructions.saturating_add(budget);
        while self.instructions < until {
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

        // A pinned seed is imposed by rewriting srand's stacked argument at
        // its entry, before either implementation reads it -- the one place
        // the fix applies identically whether the function then runs emulated
        // or ported.
        if let Some(pin) = self.pinned_seed {
            let entry =
                x86::linear(crate::hooks::IMAGE_SEGMENT, 0) + crate::shims::SEED_RANDOM_IMAGE;
            if x86::linear(self.cpu.seg[1], self.cpu.ip) == entry {
                let argument = x86::linear(self.cpu.seg[2], self.cpu.gpr[4]) + 4;
                self.mem.write16(argument, pin);
            }
        }

        // A ported function replaces the original from its entry point. This
        // has to happen in the machine's own step, not in whatever tool
        // happens to be driving it, or the ports exist without ever running.
        if self.port_mode != PortMode::Emulate && !self.running_original {
            if let Some(hook) = self.hook_here() {
                let name = hook.function.name;
                // Describe the call before running it: the port returns from
                // the call, which moves the stack the arguments sit on.
                let seen = self.ported_calls.get(name).copied().unwrap_or(0);
                let describing = (self.port_log == PortLog::Calls && seen < PORT_LOG_LIMIT)
                    .then(|| self.describe_call(&hook));
                match self.port_mode {
                    PortMode::Verify => {
                        let comparison = self.shadow_call(&hook);
                        let cost = comparison.original_instructions;
                        *self.instruction_cost.entry(name).or_default() += cost;
                        if !comparison.agreed() {
                            self.divergences.push(comparison);
                        }
                    }
                    _ => {
                        self.last_port_cost = None;
                        let result = self.run_port_result(&hook);
                        if result == crate::hooks::PortResult::Waiting {
                            // The port wants a keystroke it has not got. Leave
                            // the call unmade so it is entered again. A port
                            // may still declare a price for the wait itself --
                            // a blink drawn, a poll made -- which keeps the
                            // clock moving the way the original's idle spin
                            // did; one that declared nothing waits for free,
                            // as every blocking port always has.
                            let waited = self.last_port_cost.take().unwrap_or(0);
                            self.advance_clock(waited);
                            return Some(Stop::WaitingForKey);
                        }
                        // Charge the port what the original would have cost,
                        // or the machine's clock runs fast and the game seeds
                        // itself differently. A port that declared the exact
                        // price of the path it took is charged that instead.
                        let cost = self
                            .last_port_cost
                            .take()
                            .unwrap_or(hook.function.instruction_cost);
                        self.advance_clock(cost);
                        if let crate::hooks::PortResult::Exited(code) = result {
                            return Some(Stop::Exited(code));
                        }
                    }
                }
                if let Some(call) = describing {
                    eprintln!("port  {call} = {}", self.describe_result(&hook));
                    if seen + 1 == PORT_LOG_LIMIT {
                        eprintln!("port  {name}: counting further calls rather than listing them");
                    }
                }
                *self.ported_calls.entry(name).or_default() += 1;
                return None;
            }
        }

        self.instructions += 1;
        // Several ports report values derived from elapsed time, so the bus
        // needs to see the same clock the machine runs on.
        self.mem.instructions = self.instructions;
        if !self.timer_frozen {
            self.until_next_tick -= 1;
            if self.until_next_tick == 0 {
                self.until_next_tick = self.instructions_per_tick;
                self.advance_timer_tick();
            }
        }

        match self.cpu.step(&mut self.mem) {
            Ok(()) => None,
            Err(e) => Some(Stop::Cpu(e)),
        }
    }

    /// Account for instructions without executing them.
    ///
    /// Used when a ported function stands in for the original: no instructions
    /// were interpreted, but the same amount of emulated time passed.
    /// Write bytes to a handle. Answers the count written, or an error code.
    ///
    /// Deliberately separate from *delivering* that answer. An interrupt
    /// reports failure by setting the carry in the flags word the `INT`
    /// instruction stacked; a ported function reaching the same operation has
    /// no such frame, and writing to where one would be corrupts its caller's
    /// stack -- which is exactly what happened the first time this was shared.
    pub fn perform_write(&mut self, handle: u16, from: u32, count: u16) -> Result<u16, u16> {
        let end = (from as usize + count as usize).min(self.mem.ram.len());
        let bytes: Vec<u8> = self.mem.ram[from as usize..end].to_vec();

        // Handles one and two are the console, which cannot fail.
        if handle == 1 || handle == 2 {
            self.dos.console.extend_from_slice(&bytes);
            return Ok(bytes.len() as u16);
        }
        let file = self.dos.file_mut(handle)?;
        let at = file.position;
        if file.data.len() < at + bytes.len() {
            file.data.resize(at + bytes.len(), 0);
        }
        file.data[at..at + bytes.len()].copy_from_slice(&bytes);
        file.position += bytes.len();
        Ok(bytes.len() as u16)
    }

    /// Deliver a DOS answer the way a *called function* does: carry in the
    /// live flags, not in a stacked frame.
    fn set_direct_result(&mut self, outcome: Result<u16, u16>) {
        match outcome {
            Ok(value) => {
                self.cpu.flags &= !x86::CF;
                self.set_ax(value);
            }
            Err(code) => {
                self.cpu.flags |= x86::CF;
                self.set_ax(code);
            }
        }
    }

    pub fn dos_write(&mut self, handle: u16, from: u32, count: u16) {
        let outcome = self.perform_write(handle, from, count);
        self.set_direct_result(outcome);
    }

    /// Close a handle. On success DOS leaves AX as it found it, so this does
    /// too -- the caller sees whatever the request left there.
    /// Move a file's position. Answers where it ended up.
    pub fn perform_seek(&mut self, handle: u16, offset: i32, whence: u8) -> Result<u32, u16> {
        let file = self.dos.file_mut(handle)?;
        let base = match whence {
            0 => 0i64,
            1 => file.position as i64,
            _ => file.data.len() as i64,
        };
        let at = (base + offset as i64).clamp(0, file.data.len() as i64) as usize;
        file.position = at;
        Ok(at as u32)
    }

    /// Read from a file into memory. Answers how many bytes arrived, which is
    /// short of what was asked for at the end of the file and is not an error.
    pub fn perform_read(&mut self, handle: u16, into: u32, want: u16) -> Result<u16, u16> {
        let file = self.dos.file_mut(handle)?;
        let start = file.position.min(file.data.len());
        let end = (start + want as usize).min(file.data.len());
        let chunk = file.data[start..end].to_vec();
        file.position = end;
        self.mem.write_bytes(into, &chunk);
        Ok(chunk.len() as u16)
    }

    pub fn dos_seek(&mut self, handle: u16, offset: i32, whence: u8) {
        match self.perform_seek(handle, offset, whence) {
            Ok(at) => {
                self.cpu.flags &= !x86::CF;
                self.set_ax(at as u16);
                self.cpu.gpr[x86_reg::DX] = (at >> 16) as u16;
            }
            Err(code) => {
                self.cpu.flags |= x86::CF;
                self.set_ax(code);
            }
        }
    }

    pub fn dos_read(&mut self, handle: u16, into: u32, want: u16) {
        let outcome = self.perform_read(handle, into, want);
        self.set_direct_result(outcome);
    }

    /// The tick count and the midnight flag.
    ///
    /// The flag is always clear: the count is derived from instructions
    /// retired, and no run has ever been long enough to wrap a day.
    pub fn timer_ticks(&self) -> (u32, bool) {
        (self.ticks(), false)
    }

    /// Run a far call to `segment:offset` and return when it comes back.
    ///
    /// Call something entered by *near* call, where only the offset is stacked.
    ///
    /// A near callee returns with `ret`, popping two bytes rather than four, so
    /// [`Machine::call_far`] cannot be used for one: its four-byte sentinel is
    /// never reached and it spins to its budget instead. The graphics driver's
    /// internals are all near, so any port reaching one needs this.
    pub fn call_near(&mut self, segment: u16, offset: u16) {
        const NEVER: u16 = 0xFFFF;
        const BUDGET: u64 = 2_000_000;

        // Where the machine stood before the call, put back once the callee
        // has returned. The sentinel the return is detected by is not a place,
        // and leaving it in CS or IP hands the caller's next instruction to
        // nowhere -- which is invisible when a far hook's own return pops both
        // off the stack, and fatal the first time a near-hooked port dispatches
        // through here and its emulated caller runs on with CS still 0xFFFF.

        let ss = self.cpu.seg[x86_seg::SS];
        let sp = self.cpu.gpr[x86_reg::SP].wrapping_sub(2);
        self.cpu.gpr[x86_reg::SP] = sp;
        self.mem.write16(x86::linear(ss, sp), NEVER);

        // Where the machine stood, put back once the callee returns. The
        // return is detected by the sentinel arriving in the instruction
        // pointer, and leaving the sentinel there poisons whoever looks next
        // -- see call_far for the shape that bit.
        let (held_cs, held_ip) = (self.cpu.seg[x86_seg::CS], self.cpu.ip);

        self.cpu.seg[x86_seg::CS] = segment;
        self.cpu.ip = offset;

        for _ in 0..BUDGET {
            if self.cpu.ip == NEVER {
                self.cpu.seg[x86_seg::CS] = held_cs;
                self.cpu.ip = held_ip;
                return;
            }
            if let Some(stop) = self.step() {
                if std::env::var_os("QMAJIK_CALL_DEBUG").is_some() {
                    eprintln!(
                        "call_near({segment:04X}:{offset:04X}) stopped early: {stop} at {}",
                        self.location()
                    );
                }
                return;
            }
        }
        if std::env::var_os("QMAJIK_CALL_DEBUG").is_some() {
            eprintln!(
                "call_near({segment:04X}:{offset:04X}) exhausted its budget at {}",
                self.location()
            );
        }
    }

    /// Used by ports that dispatch through a pointer. The return is detected by
    /// arriving at the address pushed, which is deliberately one that can never
    /// be executed.
    ///
    /// It used to watch for the stack settling back to where it started, which
    /// is wrong for two shapes this program uses. A callee that removes its
    /// caller's arguments leaves the stack pointer *above* the mark, so the
    /// equality never holds and the loop ran two million instructions of
    /// whatever followed. And two calls that share an argument -- one pushes
    /// three, takes back two, and the next reads the leftover -- pass through the
    /// mark while the callee is still running, so it returned early.
    ///
    /// Watching the address is right for both, and it deliberately does not touch
    /// the stack pointer afterwards: wherever the callee left it is the answer,
    /// including when the callee removed the arguments itself.
    pub fn call_far(&mut self, segment: u16, offset: u16) {
        const NEVER: u16 = 0xFFFF;
        const BUDGET: u64 = 2_000_000;

        // Put back once the callee has returned, as call_near does: the
        // sentinel is a detection value, not a place the machine can stand.

        let ss = self.cpu.seg[x86_seg::SS];
        let sp = self.cpu.gpr[x86_reg::SP].wrapping_sub(4);
        self.cpu.gpr[x86_reg::SP] = sp;
        self.mem.write16(x86::linear(ss, sp), NEVER);
        self.mem.write16(x86::linear(ss, sp.wrapping_add(2)), NEVER);

        // Where the machine stood, put back once the callee returns. The
        // return is detected by the callee's RETF popping the sentinel into
        // CS and IP, and until this restored them the sentinel *stayed* there.
        // A port entered by far call never noticed -- returning from it pops a
        // real CS over the poison -- but a port entered by near call keeps its
        // caller's CS, and the first one that reached a callee this way came
        // back to FFFF:xxxx and marched off into unmapped memory.
        let (held_cs, held_ip) = (self.cpu.seg[x86_seg::CS], self.cpu.ip);

        self.cpu.seg[x86_seg::CS] = segment;
        self.cpu.ip = offset;

        for _ in 0..BUDGET {
            if self.cpu.seg[x86_seg::CS] == NEVER && self.cpu.ip == NEVER {
                self.cpu.seg[x86_seg::CS] = held_cs;
                self.cpu.ip = held_ip;
                return;
            }
            if let Some(stop) = self.step() {
                if std::env::var_os("QMAJIK_CALL_DEBUG").is_some() {
                    eprintln!(
                        "call_far({segment:04X}:{offset:04X}) stopped early: {stop} at {}",
                        self.location()
                    );
                }
                return;
            }
        }
        if std::env::var_os("QMAJIK_CALL_DEBUG").is_some() {
            eprintln!(
                "call_far({segment:04X}:{offset:04X}) exhausted its budget at {}",
                self.location()
            );
        }
    }

    /// The date, as year, month, day and day of the week.
    pub fn dos_date(&self) -> (u16, u8, u8, u8) {
        let c = &self.dos.clock;
        // The weekday the emulated clock's date fell on.
        (c.year, c.month, c.day, 6)
    }

    /// The time, to hundredths.
    pub fn dos_time(&self) -> (u8, u8, u8, u8) {
        let c = &self.dos.clock;
        (c.hour, c.minute, c.second, c.hundredths)
    }

    /// An interrupt vector, as segment and offset.
    pub fn dos_vector(&self, vector: u8) -> (u16, u16) {
        let at = vector as u32 * 4;
        (self.mem.read16(at + 2), self.mem.read16(at))
    }

    pub fn dos_set_vector(&mut self, vector: u8, segment: u16, offset: u16) {
        let at = vector as u32 * 4;
        self.mem.write16(at, offset);
        self.mem.write16(at + 2, segment);
    }

    /// Open a file named at `name_at`, answering a handle.
    pub fn dos_open(&mut self, name_at: u32, writable: bool) {
        let name = crate::dosapi::read_cstr(&self.mem.ram, name_at, 128);
        let outcome = self.dos.open(&name, writable);
        self.set_direct_result(outcome);
    }

    pub fn dos_open_named(&mut self, name: &str, writable: bool) {
        let outcome = self.dos.open(name, writable);
        self.set_direct_result(outcome);
    }

    pub fn dos_close(&mut self, handle: u16) {
        match self.dos.close(handle) {
            Ok(()) => self.cpu.flags &= !x86::CF,
            Err(code) => {
                self.cpu.flags |= x86::CF;
                self.set_ax(code);
            }
        }
    }

    /// Charge the clock for work a port did instantly. Public so a harness that
    /// runs ports itself keeps the clock honest.
    pub fn advance_clock_for(&mut self, instructions: u64) {
        self.advance_clock(instructions);
    }

    fn advance_clock(&mut self, instructions: u64) {
        for _ in 0..instructions {
            self.instructions += 1;
            if self.timer_frozen {
                continue;
            }
            self.until_next_tick -= 1;
            if self.until_next_tick == 0 {
                self.until_next_tick = self.instructions_per_tick;
                self.advance_timer_tick();
            }
        }
        self.mem.instructions = self.instructions;
    }

    /// Advance the BIOS tick counter the timer interrupt would normally bump.
    ///
    /// This is not optional bookkeeping. Turbo C's `delay()` reads 0040:006C
    /// directly and spins until the value changes, so a counter that never
    /// moves hangs the program outright — which is exactly what it did before
    /// this existed.
    fn advance_timer_tick(&mut self) {
        let ticks = self.ticks().wrapping_add(1);
        self.mem
            .write16(x86::linear(BDA_SEGMENT, 0x6C), ticks as u16);
        self.mem
            .write16(x86::linear(BDA_SEGMENT, 0x6E), (ticks >> 16) as u16);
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
            // Mouse driver. None is installed, which AX=0 reports.
            0x33 => {
                self.set_ax(0);
                self.cpu.gpr[x86_reg::BX] = 0;
            }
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
        (self.instructions / self.instructions_per_tick) as u32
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
            // Wait for a key.
            0x00 | 0x10 => match self.take_key() {
                Some(key) => self.set_ax(key),
                None => {
                    // Rewind to re-execute this same INT next time round. The
                    // program is blocked on input, so the machine should idle
                    // here rather than invent a keystroke.
                    self.cpu.seg[x86_seg::CS] = SHIM_SEGMENT;
                    self.cpu.ip = 0x16;
                    return Some(Stop::WaitingForKey);
                }
            },
            // Is a key available? The zero flag says no.
            0x01 | 0x11 => {
                let peek = self.peek_key();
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

    // ---- the BIOS keyboard ring buffer ------------------------------------
    //
    // Keys live in the BIOS data area rather than in a side channel, because
    // programs of this era read the buffer directly at least as often as they
    // call INT 16h. Maintaining the real structure means both work.

    fn keyboard_head(&self) -> u16 {
        self.mem.read16(x86::linear(BDA_SEGMENT, 0x1A))
    }

    fn keyboard_tail(&self) -> u16 {
        self.mem.read16(x86::linear(BDA_SEGMENT, 0x1C))
    }

    fn advance(at: u16) -> u16 {
        let next = at + 2;
        if next >= KEYBOARD_BUFFER_END {
            KEYBOARD_BUFFER_START
        } else {
            next
        }
    }

    /// Queue a keystroke, as a BIOS scan-code/ASCII word.
    ///
    /// A full buffer drops the key, exactly as the real BIOS does.
    pub fn push_key(&mut self, key: u16) {
        let tail = self.keyboard_tail();
        let next = Self::advance(tail);
        if next == self.keyboard_head() {
            return;
        }
        self.mem.write16(x86::linear(BDA_SEGMENT, tail), key);
        self.mem.write16(x86::linear(BDA_SEGMENT, 0x1C), next);
    }

    pub fn peek_key(&self) -> Option<u16> {
        let head = self.keyboard_head();
        if head == self.keyboard_tail() {
            return None;
        }
        Some(self.mem.read16(x86::linear(BDA_SEGMENT, head)))
    }

    pub(crate) fn take_key(&mut self) -> Option<u16> {
        let head = self.keyboard_head();
        if head == self.keyboard_tail() {
            return None;
        }
        let key = self.mem.read16(x86::linear(BDA_SEGMENT, head));
        self.mem
            .write16(x86::linear(BDA_SEGMENT, 0x1A), Self::advance(head));
        Some(key)
    }

    /// Serve a BIOS video request made by a port rather than by an interrupt.
    ///
    /// Deliberately the handler *without* its unwinding. An interrupt reaches
    /// the handler with a frame on the stack and leaves through an `IRET` that
    /// removes it; a called function has no such frame, and unwinding one that
    /// was never pushed takes six bytes off its caller's stack -- which put
    /// three ports six bytes out with a segment made of leftovers before this
    /// was noticed. Same fault the DOS calls had, same split.
    pub fn bios_video_request(&mut self) -> Option<Stop> {
        self.int10_body()
    }

    fn int10(&mut self) -> Option<Stop> {
        let stop = self.int10_body();
        if stop.is_none() {
            self.iret();
        }
        stop
    }

    fn int10_body(&mut self) -> Option<Stop> {
        if std::env::var_os("QMAJIK_TRACE_INT10").is_some() {
            eprintln!(
                "INT 10h AX={:04X} BX={:04X} CX={:04X} DX={:04X}",
                self.ax(),
                self.cpu.gpr[x86_reg::BX],
                self.cpu.gpr[x86_reg::CX],
                self.cpu.gpr[x86_reg::DX]
            );
        }
        match self.ah() {
            // Set video mode.
            0x00 => {
                let mode = self.al();
                self.video_mode = mode;
                self.mem.ram[x86::linear(BDA_SEGMENT, 0x49) as usize] = mode;
                // The adapter needs to know too: the mode decides how much of
                // display memory is actually visible.
                self.mem.ega.mode_number = mode;
                // Setting a mode reloads the adapter's default palette. That
                // is not incidental: a program that set its own palette for
                // one screen and then switches modes expects the standard
                // colours back, and will not reprogram them.
                self.mem.ega.reset_palette();
                if std::env::var_os("QMAJIK_TRACE_VIDEO").is_some() {
                    eprintln!("set video mode {mode:02X}");
                }
            }
            // Set cursor shape, or select the active page: neither matters
            // once the game is in graphics mode.
            0x01 | 0x05 => {}
            // Set cursor position.
            0x02 => {
                self.cursor_row = (self.cpu.gpr[x86_reg::DX] >> 8) as u8;
                self.cursor_column = self.cpu.gpr[x86_reg::DX] as u8;
            }
            // Read cursor position and shape.
            0x03 => {
                self.cpu.gpr[x86_reg::CX] = 0x0607;
                self.cpu.gpr[x86_reg::DX] =
                    ((self.cursor_row as u16) << 8) | self.cursor_column as u16;
            }
            // Read the character and attribute under the cursor. The graphics
            // library uses this while working out what adapter is fitted.
            0x08 => {
                let at = text_cell(self.cursor_row, self.cursor_column);
                let ch = self.mem.ram[at as usize];
                let attr = self.mem.ram[at as usize + 1];
                self.set_ax(((attr as u16) << 8) | ch as u16);
            }
            // Write a character, with or without its attribute.
            0x09 | 0x0A => {
                let ch = self.al();
                let attr = (self.cpu.gpr[x86_reg::BX] >> 8) as u8;
                let count = self.cpu.gpr[x86_reg::CX].max(1);
                for i in 0..count {
                    let column = self.cursor_column.saturating_add(i as u8);
                    if column as u16 >= TEXT_COLUMNS {
                        break;
                    }
                    let at = text_cell(self.cursor_row, column) as usize;
                    self.mem.ram[at] = ch;
                    if self.ah() == 0x09 {
                        self.mem.ram[at + 1] = attr;
                    }
                }
            }
            // Teletype output: the one that actually advances the cursor.
            0x0E => {
                let ch = self.al();
                self.write_teletype(ch);
            }
            // Scroll a window. Only a full-window clear is ever asked for
            // here, which is what AL=0 means.
            0x06 | 0x07 => {
                let blank = ((self.cpu.gpr[x86_reg::BX] >> 8) << 8) | 0x20;
                for row in 0..TEXT_ROWS {
                    for column in 0..TEXT_COLUMNS {
                        let at = text_cell(row as u8, column as u8);
                        self.mem.write16(at, blank);
                    }
                }
            }
            // Get current mode.
            0x0F => {
                let columns = self.mem.read16(x86::linear(BDA_SEGMENT, 0x4A));
                self.set_ax(((columns as u16) << 8) | self.video_mode as u16);
                self.cpu.gpr[x86_reg::BX] = 0;
            }
            // Palette and DAC services. The values matter to what is on
            // screen, so they are recorded rather than dropped.
            // Palette programming. These have to be *applied*, not merely
            // noted: the game sets its whole palette through AL=02, and
            // running on the adapter's power-on defaults instead gives it the
            // harsh primaries of a CGA rather than the colours it chose.
            0x10 => {
                // What identifies the call depends on which one it is. Setting a
                // single register takes it in BX; setting the whole palette takes
                // a table at ES:DX and leaves BX holding whatever it held, so
                // recording BX there compares a scratch register and reports a
                // difference that means nothing. The table is what decides the
                // colours, so that is what is recorded for those.
                const WHOLE_PALETTE: u8 = 0x02;
                const PALETTE_BYTES: u16 = 17;
                let identity = if self.al() == WHOLE_PALETTE {
                    let at = x86::linear(self.cpu.seg[x86_seg::ES], self.cpu.gpr[x86_reg::DX]);
                    (0..PALETTE_BYTES)
                        .map(|i| u16::from(self.mem.read8(at + u32::from(i))))
                        .fold(0u16, |sum, byte| sum.wrapping_mul(31).wrapping_add(byte))
                } else {
                    self.cpu.gpr[x86_reg::BX]
                };
                self.palette_calls.push((self.ax(), identity));
                let bx = self.cpu.gpr[x86_reg::BX];
                match self.al() {
                    // Set one palette register: BL selects it, BH is the value.
                    0x00 => {
                        let index = (bx & 0x0F) as usize;
                        let value = (bx >> 8) as u8 & 0x3F;
                        if std::env::var_os("QMAJIK_TRACE_PALETTE").is_some() {
                            eprintln!("@{} palette[{index}] = {value:02X}", self.instructions);
                        }
                        self.mem.ega.palette[index] = value;
                    }
                    // Set the border colour, which we do not draw.
                    0x01 => {}
                    // Set all sixteen registers plus the border from the
                    // seventeen bytes at ES:DX.
                    //
                    // KNOWN ISSUE, deliberately not applied. The table the
                    // game passes is [00 01 00 00 04 07 00 ...], which maps
                    // index 15 to black -- yet it draws its status panel and
                    // messages in index 15, and the original plainly shows
                    // them. Applying this faithfully makes the game's own text
                    // disappear, so our understanding is wrong somewhere
                    // upstream, not here.
                    //
                    // Captures from the original point at where: its dungeon
                    // floors are white where ours come out blue, so the colour
                    // indices we produce are not the ones it draws with. Until
                    // that is chased down the adapter keeps its power-on
                    // palette, under which the game is at least legible.
                    0x02 => {
                        if std::env::var_os("QMAJIK_TRACE_PALETTE").is_some() {
                            // The table is addressed ES:DX. Dump that offset
                            // through each plausible segment: a wrong ES shows
                            // up as one of them looking like a sensible
                            // palette while the others do not.
                            let dx = self.cpu.gpr[x86_reg::DX];
                            for (name, seg) in [
                                ("ES", self.cpu.seg[x86_seg::ES]),
                                ("DS", self.cpu.seg[x86_seg::DS]),
                                ("SS", self.cpu.seg[x86_seg::SS]),
                                ("CS", self.cpu.seg[x86_seg::CS]),
                            ] {
                                let at = x86::linear(seg, dx) as usize;
                                eprintln!(
                                    "  {name}:{dx:04X} (seg {seg:04X}) -> {:02X?}",
                                    &self.mem.ram[at..at + 17]
                                );
                            }
                        }
                    }
                    // Blink/intensity select changes how attribute bit 7 is
                    // read in text mode; nothing in graphics mode depends on
                    // it.
                    0x03 => {}
                    _ => return Some(self.unimplemented(0x10)),
                }
            }
            // Set the background or border colour in the older CGA-style call.
            0x0B => {
                self.palette_calls
                    .push((self.ax(), self.cpu.gpr[x86_reg::BX]));
            }
            // Character generator information.
            //
            // The graphics library asks this to size the text screen, and the
            // one caller in this binary reads DL alone -- it saves and restores
            // BP around the call, throwing the font pointer away. So the row
            // count is what has to be right. ES:BP still points somewhere
            // valid; if text ever renders blank, this is where the actual
            // bitmaps would need to go.
            0x11 if self.al() == 0x30 => {
                self.cpu.gpr[x86_reg::CX] = crate::rom_font::GLYPH_BYTES as u16;
                let rows_minus_one = TEXT_ROWS - 1;
                self.cpu.gpr[x86_reg::DX] = (self.cpu.gpr[x86_reg::DX] & 0xFF00) | rows_minus_one;
                self.cpu.seg[x86_seg::ES] = SHIM_SEGMENT;
                self.cpu.gpr[x86_reg::BP] = FONT_TABLE_OFFSET;
            }
            // EGA/VGA configuration. BL=10h asks what the adapter is.
            0x12 if (self.cpu.gpr[x86_reg::BX] & 0xFF) == 0x10 => {
                // BH=0 says a colour display. BL is the memory size, and it
                // decides which driver BGI selects: 64 KB picks EGA64, whose
                // 640x350 mode has four colours, while 256 KB picks the
                // sixteen-colour EGA. The game's own banner offers "EGA HI",
                // and its artwork and palette are four-colour throughout.
                // Reporting 64 KB makes BGI choose its four-colour EGA64
                // driver, and the game rejects that outright and exits, so it
                // genuinely wants the sixteen-colour card.
                self.cpu.gpr[x86_reg::BX] = 0x0003;
                self.cpu.gpr[x86_reg::CX] = 0x0009;
            }
            // Display combination code.
            //
            // This call is the standard way a program tells a VGA from
            // anything older: a pre-VGA BIOS leaves AL alone, so returning AL
            // = 1Ah is what says the function exists at all. Reporting an EGA
            // here makes the game load its EGA artwork and settle for the
            // sixteen-colour 640x350 mode, when it ships VGA artwork and says
            // on its own title screen that it supports 640x480.
            0x1A => {
                self.set_ax(0x1A1A);
                // BL is the active display: 08 is a VGA with an analogue
                // colour monitor. BH is the inactive one, of which there is
                // none.
                self.cpu.gpr[x86_reg::BX] = 0x0008;
            }
            _ => return Some(self.unimplemented(0x10)),
        }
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

            // Free a block.
            0x49 => {
                let block = self.cpu.seg[x86_seg::ES];
                self.dos.free(block);
                self.set_result(Ok(()));
            }

            // Resize the block at ES to BX paragraphs. Turbo C's heap grows by
            // repeatedly enlarging the program's own block, and it relies on
            // being refused once something else is in the way.
            0x4A => {
                let block = self.cpu.seg[x86_seg::ES];
                let want = self.cpu.gpr[x86_reg::BX];
                match self.dos.resize(block, want) {
                    Ok(()) => self.set_result(Ok(())),
                    Err(available) => {
                        self.cpu.gpr[x86_reg::BX] = available;
                        self.set_result(Err(crate::dosapi::ERR_INSUFFICIENT_MEMORY));
                    }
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
                        if std::env::var_os("QMAJIK_TRACE_READS").is_some() {
                            eprintln!(
                                "read {} @{start} want {want} got {} (size {})",
                                file.name,
                                chunk.len(),
                                file.data.len()
                            );
                        }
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
                let count = self.cpu.gpr[x86_reg::CX];
                let from = x86::linear(self.cpu.seg[x86_seg::DS], self.cpu.gpr[x86_reg::DX]);
                match self.perform_write(handle, from, count) {
                    Ok(written) => {
                        self.set_ax(written);
                        self.set_result(Ok(()));
                    }
                    Err(code) => self.set_result(Err(code)),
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

            // Get or set file attributes. The graphics library uses the query
            // form to check a driver file is present before loading it.
            0x43 => {
                let name = self.dos_string();
                let exists = self.dos.resolve(&name).is_some();
                if exists {
                    // A plain file: no read-only, hidden, system or directory
                    // bits set.
                    self.cpu.gpr[x86_reg::CX] = 0;
                    self.set_result(Ok(()));
                } else {
                    self.set_result(Err(crate::dosapi::ERR_FILE_NOT_FOUND));
                }
            }

            // IOCTL. Turbo C calls the query form to find out whether a
            // handle is a file or a character device, which is how `isatty`
            // is implemented.
            0x44 => {
                let handle = self.cpu.gpr[x86_reg::BX];
                // Bit 7 distinguishes a character device from a disk file. The
                // three standard handles are the console; everything the game
                // opens is a file on drive C.
                let info = if handle <= 2 { 0x80D3 } else { 0x0002 };
                self.cpu.gpr[x86_reg::DX] = info;
                self.set_ax(info);
                self.set_result(Ok(()));
            }

            // Set the disk transfer address. Nothing consults it yet, but the
            // value is kept so a later directory search can use it.
            0x1A => {
                self.disk_transfer_address = (self.cpu.seg[x86_seg::DS], self.cpu.gpr[x86_reg::DX]);
            }

            // Character output to stdout.
            0x02 => {
                let ch = self.cpu.gpr[x86_reg::DX] as u8;
                self.dos.console.push(ch);
            }

            // Print a '$'-terminated string.
            0x09 => {
                let at = x86::linear(self.cpu.seg[x86_seg::DS], self.cpu.gpr[x86_reg::DX]);
                let mut i = at as usize;
                while i < self.mem.ram.len() && self.mem.ram[i] != b'$' {
                    self.dos.console.push(self.mem.ram[i]);
                    i += 1;
                }
            }

            // Console input status: FF means a key is waiting.
            0x0B => {
                let ready = if self.peek_key().is_some() {
                    0xFF
                } else {
                    0x00
                };
                self.set_ax((self.ax() & 0xFF00) | ready);
            }

            // Console input. AH=01 echoes, AH=07 and AH=08 do not; all three
            // block until a key arrives, which for us means idling here rather
            // than inventing one.
            0x01 | 0x07 | 0x08 => match self.take_key() {
                Some(key) => {
                    let ascii = key as u8;
                    self.set_ax((self.ax() & 0xFF00) | ascii as u16);
                    if self.ah() == 0x01 {
                        self.dos.console.push(ascii);
                    }
                }
                None => {
                    // Rewind so the call is retried once a key is queued.
                    self.cpu.seg[x86_seg::CS] = SHIM_SEGMENT;
                    self.cpu.ip = 0x21;
                    return Some(Stop::WaitingForKey);
                }
            },

            // Get the current directory into DS:SI. The game only ever works
            // in its own, so the root is the honest answer.
            0x47 => {
                let at = x86::linear(self.cpu.seg[x86_seg::DS], self.cpu.gpr[x86_reg::SI]);
                self.mem.ram[at as usize] = 0;
                self.set_result(Ok(()));
            }

            // Terminate with the code in AL.
            0x4C => return Some(Stop::Exited(self.al())),

            _ => return Some(self.unimplemented(0x21)),
        }

        self.iret();
        None
    }

    /// Teletype output, with the cursor movement and scrolling that implies.
    fn write_teletype(&mut self, ch: u8) {
        match ch {
            b'\r' => self.cursor_column = 0,
            b'\n' => self.cursor_row += 1,
            0x08 => self.cursor_column = self.cursor_column.saturating_sub(1),
            _ => {
                let at = text_cell(self.cursor_row, self.cursor_column) as usize;
                self.mem.ram[at] = ch;
                self.cursor_column += 1;
                if self.cursor_column as u16 >= TEXT_COLUMNS {
                    self.cursor_column = 0;
                    self.cursor_row += 1;
                }
            }
        }
        if self.cursor_row as u16 >= TEXT_ROWS {
            // Scroll by a line, which for our purposes means moving the text
            // up and blanking the bottom row.
            let row_bytes = TEXT_COLUMNS as usize * 2;
            let base = x86::linear(TEXT_BUFFER_SEGMENT, 0) as usize;
            let used = row_bytes * TEXT_ROWS as usize;
            self.mem
                .ram
                .copy_within(base + row_bytes..base + used, base);
            for cell in 0..TEXT_COLUMNS as usize {
                let at = base + used - row_bytes + cell * 2;
                self.mem.ram[at] = b' ';
            }
            self.cursor_row = (TEXT_ROWS - 1) as u8;
        }
    }

    /// The NUL-terminated path at DS:DX that most file calls take.
    fn dos_string(&self) -> String {
        let at = x86::linear(self.cpu.seg[x86_seg::DS], self.cpu.gpr[x86_reg::DX]);
        crate::dosapi::read_cstr(&self.mem.ram, at, 128)
    }
}

/// Point every vector at our shim segment, with the vector number as offset so
/// the handler can tell which one it is.
/// Put the 8x8 character generator where a BIOS would keep it.
fn install_rom_font(mem: &mut Memory) {
    mem.write_bytes(
        x86::linear(SHIM_SEGMENT, FONT_TABLE_OFFSET),
        &crate::rom_font::ROM_FONT_8X8,
    );
}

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

/// Linear address of a text-mode cell. Each is a character byte followed by
/// an attribute byte.
fn text_cell(row: u8, column: u8) -> u32 {
    let index = (row as u32) * TEXT_COLUMNS as u32 + column as u32;
    x86::linear(TEXT_BUFFER_SEGMENT, 0) + index * 2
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
    pub const BP: usize = 5;
    pub const SI: usize = 6;
}

mod x86_seg {
    pub const ES: usize = 0;
    pub const CS: usize = 1;
    pub const SS: usize = 2;
    pub const DS: usize = 3;
}
