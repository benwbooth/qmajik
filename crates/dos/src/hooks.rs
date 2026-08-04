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
use crate::shims::{Flag, Machine as PortMachine, PortedFunction, Ref, Reg, Returns};

/// The load image starts one paragraph block past the PSP.
pub const IMAGE_SEGMENT: u16 = PSP_SEGMENT + 0x10;

/// How running the original to its return turned out.
enum Ran {
    Returned,
    /// It asked for a keystroke that has not been typed.
    Blocked,
    /// It did not come back within the budget, which means the entry address is
    /// not the function we think it is.
    Overran,
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(crate) enum PortResult {
    Returned,
    Waiting,
    Exited(u8),
}

/// A hook: the port that stands in for the original at this address.
pub struct Hook {
    pub function: PortedFunction,
}

/// Where a ported function's entry point sits once the program is loaded.
pub fn entry_linear(function: &PortedFunction) -> u32 {
    x86::linear(IMAGE_SEGMENT, 0) + function.image_offset
}

/// How a shadowed call turned out.
#[derive(Clone, Debug)]
pub struct Comparison {
    pub name: &'static str,
    /// Offsets within the original that this call actually executed.
    ///
    /// A port is checked one call at a time, so a function whose calls all take
    /// the same path is verified only along that path. The rest is written from
    /// the disassembly and unchecked -- which is precisely the state the
    /// previous attempts mistook for done. Collecting what ran makes the gap
    /// measurable instead of a matter of trust.
    pub executed: Vec<u32>,
    pub differences: Vec<String>,
    /// Set when the original drew on the display.
    ///
    /// Display memory is not rewound -- writes to it go through the adapter's
    /// latches rather than the journal, so there is nothing to undo them with.
    /// A call that draws therefore cannot be compared at all: the port would be
    /// run against a screen the original had already changed. Counted rather
    /// than reported as a difference, because the port is not what failed.
    pub drew: bool,

    /// Set when the original blocked waiting for input instead of returning.
    ///
    /// Such a call cannot be compared at all: the whole method is to run the
    /// original to its return and then run the port over the same state, and a
    /// blocking read has no return to run to. Reporting it as a divergence
    /// would be the harness accusing the port of its own limitation, so it is
    /// counted separately and left uncompared.
    pub blocked: bool,
    /// Set when the original is declared never to return at all, so no dry
    /// run was attempted. Blocking is at least an event the dry run reaches;
    /// a function that polls and then loops forever offers nothing to wait
    /// for, and running it to a budget and calling that a divergence would be
    /// the same false accusation. Counted separately, like the others.
    pub never_returns: bool,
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
/// Segment registers a function must leave as it found them.
///
/// ES is deliberately absent. Turbo C treats it as scratch -- it is the segment
/// half of whatever far pointer the function last loaded, so `les` leaves it
/// holding a value that depends on the data rather than on the caller. A port
/// working in flat addresses has no such value to leave behind, and could only
/// match by doing the segment arithmetic it exists to avoid.
///
/// This is a narrowing, and narrowings are how a wrong port passes, so it is
/// the convention that justifies it rather than convenience: DS and SS are the
/// ones a caller may rely on, and both are still compared.
const PRESERVED_SEGMENTS: [(&str, usize); 2] = [("ds", 3), ("ss", 2)];

fn gpr_index(r: Reg) -> usize {
    match r {
        Reg::Ax => 0,
        Reg::Cx => 1,
        Reg::Dx => 2,
        Reg::Bx => 3,
        Reg::Bp => 5,
        Reg::Si => 6,
        Reg::Di => 7,
    }
}

fn reg_name(r: Reg) -> &'static str {
    match r {
        Reg::Ax => "ax",
        Reg::Cx => "cx",
        Reg::Dx => "dx",
        Reg::Bx => "bx",
        Reg::Bp => "bp",
        Reg::Si => "si",
        Reg::Di => "di",
    }
}

/// Carry a stored pointer across the boundary without letting the port see how
/// it is spelled. The two halves are kept exactly as the original wrote them,
/// because a pointer that comes back normalised is not the same bytes -- and
/// the original compares pointers for equality in places.
fn pack_ref(segment: u16, offset: u16) -> Ref {
    Ref::from_raw(u32::from(segment) << 16 | u32::from(offset))
}

fn split_ref(value: Ref) -> (u16, u16) {
    let raw = value.raw();
    ((raw >> 16) as u16, raw as u16)
}

/// The machine as a port sees it: flat addresses, no segments.
///
/// This is the only place segment and offset are turned into a linear address
/// for a port's benefit. Everything on the far side of this boundary works in
/// whole numbers.
struct PortView<'a> {
    machine: &'a mut Machine,
    /// Set when the port asked to be called again rather than returning.
    waiting: bool,
    /// Whether the original was entered by a far call, which decides where its
    /// stack arguments start.
    far: bool,
    /// Which hook is running, so its scratch words can be found.
    image_offset: u32,
    /// Set when the port asked to leave through the graphics dispatcher's
    /// frame rather than by returning.
    frame_exit: bool,
    /// Set when the port ended the DOS process instead of returning.
    exit_code: Option<u8>,
}

impl PortMachine for PortView<'_> {
    fn reg(&self, r: Reg) -> u16 {
        self.machine.cpu.gpr[gpr_index(r)]
    }
    fn set_reg(&mut self, r: Reg, value: u16) {
        self.machine.cpu.gpr[gpr_index(r)] = value;
    }
    fn flag(&self, f: Flag) -> bool {
        let bit = match f {
            Flag::Carry => x86::CF,
            Flag::Zero => x86::ZF,
        };
        self.machine.cpu.flags & bit != 0
    }
    fn set_flag(&mut self, f: Flag, value: bool) {
        let bit = match f {
            Flag::Carry => x86::CF,
            Flag::Zero => x86::ZF,
        };
        if value {
            self.machine.cpu.flags |= bit;
        } else {
            self.machine.cpu.flags &= !bit;
        }
    }

    fn read8(&self, at: u32) -> u8 {
        self.machine.mem.read8(at)
    }
    fn read16(&self, at: u32) -> u16 {
        self.machine.mem.read16(at)
    }
    fn write8(&mut self, at: u32, value: u8) {
        self.machine.mem.write8(at, value);
    }
    fn write16(&mut self, at: u32, value: u16) {
        self.machine.mem.write16(at, value);
    }

    fn arg16(&self, index: u16) -> u16 {
        // At the moment a hook fires the call has stacked only its return
        // address, so the arguments begin just past it.
        let stacked = if self.far { 4 } else { 2 };
        let at = self.machine.cpu.gpr[4].wrapping_add(stacked + index * 2);
        self.machine
            .mem
            .read16(x86::linear(self.machine.cpu.seg[2], at))
    }

    fn pointer_arg(&self, index: u16) -> Option<u32> {
        let offset = self.arg16(index);
        let segment = self.arg16(index + 1);
        (offset != 0 || segment != 0).then(|| x86::linear(segment, offset))
    }

    fn read_pointer(&self, at: u32) -> Option<u32> {
        let offset = self.machine.mem.read16(at);
        let segment = self.machine.mem.read16(at + 2);
        (offset != 0 || segment != 0).then(|| x86::linear(segment, offset))
    }

    fn read_ref(&self, at: u32) -> Ref {
        let offset = self.machine.mem.read16(at);
        let segment = self.machine.mem.read16(at + 2);
        pack_ref(segment, offset)
    }
    fn write_ref(&mut self, at: u32, value: Ref) {
        let (segment, offset) = split_ref(value);
        self.machine.mem.write16(at, offset);
        self.machine.mem.write16(at + 2, segment);
    }
    fn ref_arg(&self, index: u16) -> Ref {
        pack_ref(self.arg16(index + 1), self.arg16(index))
    }
    fn write_arg16(&mut self, index: u16, value: u16) {
        let stacked = if self.far { 4 } else { 2 };
        let at = self.machine.cpu.gpr[4].wrapping_add(stacked + index * 2);
        let slot = x86::linear(self.machine.cpu.seg[2], at);
        self.machine.mem.write16(slot, value);
    }

    fn write_ref_arg(&mut self, index: u16, value: Ref) {
        let (segment, offset) = split_ref(value);
        let stacked = if self.far { 4 } else { 2 };
        let at = self.machine.cpu.gpr[4].wrapping_add(stacked + index * 2);
        let slot = x86::linear(self.machine.cpu.seg[2], at);
        self.machine.mem.write16(slot, offset);
        self.machine.mem.write16(slot + 2, segment);
    }

    fn advance_pointer_arg(&mut self, index: u16, bytes: u32) {
        // The original adds to the offset half and leaves the segment alone, so
        // a long enough walk wraps within the segment rather than moving on to
        // the next one. Reproduced rather than corrected.
        let stacked = if self.far { 4 } else { 2 };
        let at = self.machine.cpu.gpr[4].wrapping_add(stacked + index * 2);
        let slot = x86::linear(self.machine.cpu.seg[2], at);
        let moved = self.machine.mem.read16(slot).wrapping_add(bytes as u16);
        self.machine.mem.write16(slot, moved);
    }

    fn set_ref_result(&mut self, value: Ref) {
        let (segment, offset) = split_ref(value);
        // The convention returns a far pointer in DX:AX.
        self.machine.cpu.gpr[2] = segment;
        self.machine.cpu.gpr[0] = offset;
    }
    fn bytes_of(&self, value: Ref) -> u32 {
        let (segment, offset) = split_ref(value);
        x86::linear(segment, offset)
    }

    fn ref_at(&self, linear: u32) -> Ref {
        // Normalised the way the machine's own pointer arithmetic normalises:
        // as much as possible in the segment, the last four bits in the offset.
        let linear = linear & 0xF_FFFF;
        pack_ref((linear >> 4) as u16, (linear & 0xF) as u16)
    }
    fn ref_plus(&self, base: Ref, bytes: u16) -> Ref {
        let (segment, offset) = split_ref(base);
        pack_ref(segment, offset.wrapping_add(bytes))
    }
    fn ref_within(&self, block: u32, offset: u16) -> Ref {
        // The block's image offset names a paragraph boundary; the segment that
        // starts there is what the original loads.
        pack_ref(IMAGE_SEGMENT.wrapping_add((block >> 4) as u16), offset)
    }
    fn ref_in(&self, segment: Reg, offset: Reg) -> Ref {
        pack_ref(
            self.machine.cpu.gpr[gpr_index(segment)],
            self.machine.cpu.gpr[gpr_index(offset)],
        )
    }

    fn bios_video(&mut self) -> bool {
        self.machine.bios_video_request().is_none()
    }
    fn key_waiting(&mut self) -> bool {
        self.machine.peek_key().is_some()
    }
    fn take_key_peek(&mut self) -> u16 {
        self.machine.peek_key().unwrap_or(0)
    }
    fn take_key(&mut self) -> Option<u16> {
        let key = self.machine.take_key();
        self.waiting = key.is_none();
        key
    }
    fn call_through(&mut self, target: Ref, data: Ref) {
        let (segment, offset) = split_ref(target);
        let (data_segment, _) = split_ref(data);
        // The caller's own data block is put back afterwards. The wrappers all
        // save and restore it around the dispatch, and it is compared as
        // callee-saved, so leaving the driver's in place would be wrong twice.
        let restore = self.machine.cpu.seg[3];
        self.machine.cpu.seg[3] = data_segment;
        self.machine.call_far(segment, offset);
        self.machine.cpu.seg[3] = restore;
    }
    fn call_through_on_stack(
        &mut self,
        target: Ref,
        data: Ref,
        stack: Ref,
        frame_bytes: u16,
        return_site: Ref,
    ) {
        let (target_segment, target_offset) = split_ref(target);
        let (data_segment, _) = split_ref(data);
        let (stack_segment, stack_top) = split_ref(stack);
        let (return_segment, return_offset) = split_ref(return_site);
        let restore_ds = self.machine.cpu.seg[3];
        let restore_ss = self.machine.cpu.seg[2];
        let restore_sp = self.machine.cpu.gpr[4];

        let saved_sp = restore_sp.wrapping_sub(frame_bytes);
        let saved_sp_slot = stack_top.wrapping_sub(2);
        let saved_ss_slot = saved_sp_slot.wrapping_sub(2);
        self.machine
            .mem
            .write16(x86::linear(stack_segment, saved_sp_slot), saved_sp);
        self.machine
            .mem
            .write16(x86::linear(stack_segment, saved_ss_slot), restore_ss);

        self.machine.cpu.seg[3] = data_segment;
        self.machine.cpu.seg[2] = stack_segment;
        self.machine.cpu.gpr[4] = saved_ss_slot;
        self.machine.call_far(target_segment, target_offset);

        // call_far uses FFFF:FFFF as its private return sentinel. Replace its
        // now-dead words with the linked original's real far return address.
        let return_ip_slot = saved_ss_slot.wrapping_sub(4);
        self.machine
            .mem
            .write16(x86::linear(stack_segment, return_ip_slot), return_offset);
        self.machine.mem.write16(
            x86::linear(stack_segment, return_ip_slot.wrapping_add(2)),
            return_segment,
        );

        self.machine.cpu.seg[2] = restore_ss;
        self.machine.cpu.gpr[4] = restore_sp;
        self.machine.cpu.seg[3] = restore_ds;
    }
    fn set_buffer(&mut self, value: Ref) {
        let (segment, offset) = split_ref(value);
        self.machine.cpu.seg[0] = segment;
        self.machine.cpu.gpr[3] = offset;
    }
    fn set_cost(&mut self, instructions: u64) {
        self.machine.last_port_cost = Some(instructions);
    }
    fn state(&mut self) -> &mut Vec<u16> {
        self.machine
            .port_scratch
            .entry(self.image_offset)
            .or_default()
    }
    fn exit_driver_frame(&mut self) {
        self.frame_exit = true;
    }
    fn terminate(&mut self, code: u16) {
        self.exit_code = Some(code as u8);
    }
    fn buffer(&self) -> Ref {
        pack_ref(self.machine.cpu.seg[0], self.machine.cpu.gpr[3])
    }
    fn call_with(&mut self, target: Ref, arguments: &[u16]) -> u16 {
        // Pushed last-first, so the first argument ends up nearest the return
        // address -- which is what the convention means by "in order".
        for value in arguments.iter().rev() {
            let sp = self.machine.cpu.gpr[4].wrapping_sub(2);
            self.machine.cpu.gpr[4] = sp;
            let at = x86::linear(self.machine.cpu.seg[2], sp);
            self.machine.mem.write16(at, *value);
        }
        let (segment, offset) = split_ref(target);
        self.machine.call_far(segment, offset);
        // The caller removes them here, as the original's `add sp` does.
        self.machine.cpu.gpr[4] = self.machine.cpu.gpr[4].wrapping_add(arguments.len() as u16 * 2);
        self.machine.cpu.gpr[0]
    }

    fn call_leaving_arguments(&mut self, target: Ref, arguments: &[u16]) -> u16 {
        for value in arguments.iter().rev() {
            let sp = self.machine.cpu.gpr[4].wrapping_sub(2);
            self.machine.cpu.gpr[4] = sp;
            let at = x86::linear(self.machine.cpu.seg[2], sp);
            self.machine.mem.write16(at, *value);
        }
        let (segment, offset) = split_ref(target);
        self.machine.call_far(segment, offset);
        // Deliberately no adjustment: the callee has already made it.
        self.machine.cpu.gpr[0]
    }

    fn argument_address(&self, index: u16) -> Ref {
        let stacked = if self.far { 4 } else { 2 };
        let at = self.machine.cpu.gpr[4].wrapping_add(stacked + index * 2);
        pack_ref(self.machine.cpu.seg[2], at)
    }

    fn spend_milliseconds(&mut self, milliseconds: u16) {
        /// A timer tick, to the nearest millisecond -- which is what the
        /// original's own calibration uses rather than the exact 54.925.
        const MILLISECONDS_PER_TICK: u64 = 55;
        let per_tick = self.machine.instructions_per_tick;
        let instructions = u64::from(milliseconds) * per_tick / MILLISECONDS_PER_TICK;
        self.machine.advance_clock_for(instructions);
    }

    fn spend_instructions(&mut self, instructions: u64) {
        self.machine.advance_clock_for(instructions);
    }

    fn call_near_with(&mut self, target: Ref, arguments: &[u16]) -> u16 {
        for value in arguments.iter().rev() {
            let sp = self.machine.cpu.gpr[4].wrapping_sub(2);
            self.machine.cpu.gpr[4] = sp;
            let at = x86::linear(self.machine.cpu.seg[2], sp);
            self.machine.mem.write16(at, *value);
        }
        let (segment, offset) = split_ref(target);
        self.machine.call_near(segment, offset);
        self.machine.cpu.gpr[4] = self.machine.cpu.gpr[4].wrapping_add(arguments.len() as u16 * 2);
        self.machine.cpu.gpr[0]
    }

    fn scratch(&mut self, bytes: u16) -> Ref {
        // Far enough below the stack pointer that nothing the call itself
        // pushes can reach it, and inside the region the comparison treats as
        // dead. A very low stack pointer cannot afford the usual clearance;
        // saturate within the current 64K stack block rather than wrapping the
        // temporary to its high end, which would turn dead stack storage into
        // an observable write above the live frame.
        const CLEARANCE: u16 = 256;
        let sp = self.machine.cpu.gpr[4];
        let clearance = CLEARANCE.min(sp.saturating_sub(bytes));
        let at = sp.saturating_sub(clearance).saturating_sub(bytes);
        pack_ref(self.machine.cpu.seg[2], at)
    }
    fn block_at(&self, at: u32) -> Ref {
        pack_ref(self.machine.mem.read16(at), 0)
    }
    fn segment_arg_base(&self, index: u16) -> u32 {
        x86::linear(self.arg16(index), 0)
    }
    fn segment_base(&self, r: Reg) -> u32 {
        x86::linear(self.machine.cpu.gpr[gpr_index(r)], 0)
    }

    fn dos_write(&mut self, handle: u16, from: u32, count: u16) {
        self.machine.dos_write(handle, from, count);
    }
    fn dos_open(&mut self, name_at: u32, writable: bool) {
        self.machine.dos_open(name_at, writable);
    }
    fn dos_open_named(&mut self, name: &str, writable: bool) {
        self.machine.dos_open_named(name, writable);
    }
    fn read_string(&self, at: u32) -> String {
        crate::dosapi::read_cstr(&self.machine.mem.ram, at, 128)
    }
    fn dos_seek(&mut self, handle: u16, offset: i32, whence: u8) {
        self.machine.dos_seek(handle, offset, whence);
    }
    fn dos_read(&mut self, handle: u16, into: u32, want: u16) {
        self.machine.dos_read(handle, into, want);
    }
    fn timer_ticks(&mut self) -> (u32, bool) {
        self.machine.timer_ticks()
    }
    fn dos_date(&mut self) -> (u16, u8, u8, u8) {
        self.machine.dos_date()
    }
    fn dos_time(&mut self) -> (u8, u8, u8, u8) {
        self.machine.dos_time()
    }
    fn dos_vector(&mut self, vector: u8) -> Ref {
        let (segment, offset) = self.machine.dos_vector(vector);
        pack_ref(segment, offset)
    }
    fn dos_set_vector(&mut self, vector: u8, handler: Ref) {
        let (segment, offset) = split_ref(handler);
        self.machine.dos_set_vector(vector, segment, offset);
    }
    fn dos_close(&mut self, handle: u16) {
        self.machine.dos_close(handle);
    }

    fn port_in(&mut self, port: u16) -> u8 {
        use x86::Bus;
        self.machine.mem.in8(port)
    }
    fn port_out(&mut self, port: u16, value: u8) {
        use x86::Bus;
        self.machine.mem.out8(port, value);
    }

    fn image(&self, image_offset: u32) -> u32 {
        x86::linear(IMAGE_SEGMENT, 0) + image_offset
    }

    fn data(&self) -> u32 {
        x86::linear(self.machine.cpu.seg[3], 0)
    }
}

impl Machine {
    /// Look up whichever port, if any, replaces the code at the current
    /// instruction pointer.
    pub fn hook_here(&self) -> Option<Hook> {
        let at = x86::linear(self.cpu.seg[1], self.cpu.ip);
        crate::shims::PORTED
            .iter()
            .find(|f| entry_linear(f) == at)
            .filter(|f| match &self.port_filter {
                Some(only) => only.contains(f.name),
                None => true,
            })
            .map(|f| Hook { function: *f })
    }

    /// Run the port in place of the original and return from the call.
    /// Run the port in place of the original.
    ///
    /// Answers whether it returned, waited, or ended the DOS process.
    pub(crate) fn run_port_result(&mut self, hook: &Hook) -> PortResult {
        let far = hook.function.far;
        let entry_cs = self.cpu.seg[1];
        let mut view = PortView {
            image_offset: hook.function.image_offset,
            machine: self,
            far,
            waiting: false,
            frame_exit: false,
            exit_code: None,
        };
        (hook.function.run)(&mut view);
        let waiting = view.waiting;
        let frame_exit = view.frame_exit;
        let exit_code = view.exit_code;
        if !waiting && exit_code.is_none() {
            if frame_exit {
                self.return_through_driver_frame();
            } else {
                if !far {
                    // A near return cannot change CS, but a port that made a
                    // far call through the machine has the sentinel segment
                    // sitting there -- call_far ends with CS:IP at the
                    // never-executed address its detection watches for. A far
                    // return pops CS off the stack anyway; a near one has to
                    // put the entry value back.
                    self.cpu.seg[1] = entry_cs;
                }
                self.return_from_call(far);
                self.cpu.gpr[4] = self.cpu.gpr[4].wrapping_add(hook.function.pops);
            }
        }
        if let Some(code) = exit_code {
            PortResult::Exited(code)
        } else if waiting {
            PortResult::Waiting
        } else {
            PortResult::Returned
        }
    }

    /// Run a port directly, preserving the original public helper's answer:
    /// true only when it is waiting for input.
    ///
    /// The machine's normal step path uses the richer internal result so a
    /// terminating port can surface `Stop::Exited`.
    pub fn run_port(&mut self, hook: &Hook) -> bool {
        self.run_port_result(hook) == PortResult::Waiting
    }

    /// One line describing the call, for the log.
    pub fn describe_call(&self, hook: &Hook) -> String {
        let far = hook.function.far;
        let stacked = if far { 4 } else { 2 };
        let arg = |index: u16| {
            let at = self.cpu.gpr[4].wrapping_add(stacked + index * 2);
            self.mem.read16(x86::linear(self.cpu.seg[2], at))
        };
        format!(
            "{}(stack {:04X} {:04X}, ax={:04X} bx={:04X} cx={:04X} dx={:04X})",
            hook.function.name,
            arg(0),
            arg(1),
            self.cpu.gpr[0],
            self.cpu.gpr[3],
            self.cpu.gpr[1],
            self.cpu.gpr[2],
        )
    }

    /// What the port produced, in the terms its declaration says matter.
    pub fn describe_result(&self, hook: &Hook) -> String {
        match hook.function.returns {
            Returns::Word => format!("{:04X}", self.cpu.gpr[0]),
            Returns::Long => format!(
                "{:08X}",
                ((self.cpu.gpr[2] as u32) << 16) | self.cpu.gpr[0] as u32
            ),
            Returns::Carry => format!("carry {}", self.cpu.flags & x86::CF != 0),
            Returns::Zero => format!("zero {}", self.cpu.flags & x86::ZF != 0),
            Returns::Ordering => format!(
                "carry {} zero {}",
                self.cpu.flags & x86::CF != 0,
                self.cpu.flags & x86::ZF != 0
            ),
            Returns::Regs(regs) => regs
                .iter()
                .map(|r| format!("{}={:04X}", reg_name(*r), self.cpu.gpr[gpr_index(*r)]))
                .collect::<Vec<_>>()
                .join(" "),
            Returns::CarryAndRegs(regs) => {
                let carried = format!("carry {}", self.cpu.flags & x86::CF != 0);
                regs.iter()
                    .map(|r| format!("{}={:04X}", reg_name(*r), self.cpu.gpr[gpr_index(*r)]))
                    .fold(carried, |line, reg| format!("{line} {reg}"))
            }
        }
    }

    /// Unwind the graphics dispatcher's frame as the driver's shared exit
    /// (0A55:00A3) does: discard the near return address, restore SI and DS,
    /// and return far to whoever called the dispatcher.
    ///
    /// The original spells the discard as a `pop si` immediately overwritten
    /// by the next one, so SI ends up holding what the dispatcher saved --
    /// which is the operation number the far caller loaded.
    fn return_through_driver_frame(&mut self) {
        let ss = self.cpu.seg[2];
        let sp = self.cpu.gpr[4];
        self.cpu.gpr[6] = self.mem.read16(x86::linear(ss, sp.wrapping_add(2)));
        self.cpu.seg[3] = self.mem.read16(x86::linear(ss, sp.wrapping_add(4)));
        self.cpu.ip = self.mem.read16(x86::linear(ss, sp.wrapping_add(6)));
        self.cpu.seg[1] = self.mem.read16(x86::linear(ss, sp.wrapping_add(8)));
        self.cpu.gpr[4] = sp.wrapping_add(10);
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
    fn run_original_to_return(
        &mut self,
        far: bool,
        pops: u16,
        frame_exit: bool,
        budget: u64,
        executed: &mut Vec<u32>,
    ) -> Ran {
        let ss = self.cpu.seg[2];
        let sp = self.cpu.gpr[4];
        let return_ip = self.mem.read16(x86::linear(ss, sp));
        let return_cs = if far {
            self.mem.read16(x86::linear(ss, sp.wrapping_add(2)))
        } else {
            self.cpu.seg[1]
        };
        // A function that removes its own arguments settles higher than one
        // that leaves them to the caller, and watching for the wrong height
        // means never seeing the return at all.
        let settled_sp = sp.wrapping_add(if far { 4 } else { 2 }).wrapping_add(pops);
        // A driver vector may leave through the dispatcher's frame instead of
        // returning to it: past the near return address and the dispatcher's
        // saved SI and DS sits the far return it unwinds to. Watched as a
        // second exit, because which way such a vector leaves depends on the
        // data it finds.
        let frame_return = frame_exit.then(|| {
            (
                self.mem.read16(x86::linear(ss, sp.wrapping_add(6))),
                self.mem.read16(x86::linear(ss, sp.wrapping_add(8))),
                sp.wrapping_add(10),
            )
        });

        let image = x86::linear(IMAGE_SEGMENT, 0);
        for _ in 0..budget {
            let at = x86::linear(self.cpu.seg[1], self.cpu.ip);
            if at >= image {
                executed.push(at - image);
            }
            match self.step() {
                None => {}
                Some(crate::machine::Stop::WaitingForKey) => return Ran::Blocked,
                Some(_) => return Ran::Overran,
            }
            if self.cpu.ip == return_ip
                && self.cpu.seg[1] == return_cs
                && self.cpu.gpr[4] == settled_sp
            {
                return Ran::Returned;
            }
            if let Some((ip, cs, settled)) = frame_return {
                if self.cpu.ip == ip && self.cpu.seg[1] == cs && self.cpu.gpr[4] == settled {
                    return Ran::Returned;
                }
            }
        }
        Ran::Overran
    }

    /// Execute one call both ways over the same starting state and compare.
    ///
    /// The machine is left as the port left it, so a run can continue
    /// afterwards with the ported implementation in charge.
    pub fn shadow_call(&mut self, hook: &Hook) -> Comparison {
        // A hook whose original never returns has nothing to dry-run: there is
        // no return to run it to, and no budget makes one exist. The port runs
        // for real -- the session continues on its result -- and the call is
        // reported as uncomparable rather than compared.
        if crate::shims::NEVER_RETURNS.contains(&hook.function.image_offset) {
            self.last_port_cost = None;
            let _ = self.run_port_result(hook);
            // Charge the clock exactly as Port mode would, or the verify
            // run's timeline drifts from the played one by this call's whole
            // cost and every comparison afterwards happens in a different
            // dungeon.
            let cost = self
                .last_port_cost
                .take()
                .unwrap_or(hook.function.instruction_cost);
            self.advance_clock_for(cost);
            return Comparison {
                name: hook.function.name,
                executed: Vec::new(),
                differences: Vec::new(),
                drew: false,
                blocked: false,
                never_returns: true,
                original_instructions: cost,
            };
        }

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
        // Rewinding memory is not enough on its own: a call that closes a
        // handle or allocates a block changes state that does not live in RAM,
        // and the port would then run against a machine the original had
        // already altered rather than against the same starting state.
        let dos_before = self.dos.clone();
        let before = self.instructions;
        self.mem.begin_journal();
        let mut executed = Vec::new();
        // Generous, because it is only a cap: it costs nothing until a call
        // runs long. Two hundred thousand was not, and a function averaging
        // 184,912 instructions was reported as never returning -- the harness
        // accusing the port of its own impatience, which is a habit it has.
        let ran = self.run_original_to_return(
            hook.function.far,
            hook.function.pops,
            crate::shims::DRIVER_FRAME_EXITS.contains(&hook.function.image_offset),
            4_000_000,
            &mut executed,
        );
        let original_instructions = self.instructions - before;
        self.running_original = was_running_original;
        let original_cpu = self.cpu.clone();
        let original_writes = self.mem.take_journal();

        if matches!(ran, Ran::Overran) {
            differences.push("the original did not return within its budget".into());
        }
        let drew = self.mem.touched_video;

        // Rewind and hand the same state to the port.
        self.mem.rollback(&original_writes);
        self.dos = dos_before;
        self.cpu = entry_cpu;
        self.mem.begin_journal();
        let _ = self.run_port_result(hook);
        let port_cpu = self.cpu.clone();
        let port_writes = self.mem.take_journal();

        // Whatever the function's declaration says the caller may rely on.
        // Anything else is scratch by the convention, and comparing it would
        // report differences that are not defects.
        match hook.function.returns {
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
            Returns::Carry => {
                let original = original_cpu.flags & x86::CF != 0;
                let ported = port_cpu.flags & x86::CF != 0;
                if original != ported {
                    differences.push(format!("carry: original {original}, port {ported}"));
                }
            }
            Returns::Zero => {
                let original = original_cpu.flags & x86::ZF != 0;
                let ported = port_cpu.flags & x86::ZF != 0;
                if original != ported {
                    differences.push(format!("zero: original {original}, port {ported}"));
                }
            }
            Returns::Ordering => {
                for (name, bit) in [("carry", x86::CF), ("zero", x86::ZF)] {
                    let original = original_cpu.flags & bit != 0;
                    let ported = port_cpu.flags & bit != 0;
                    if original != ported {
                        differences.push(format!("{name}: original {original}, port {ported}"));
                    }
                }
            }
            Returns::Regs(regs) => {
                for r in regs {
                    let index = gpr_index(*r);
                    if original_cpu.gpr[index] != port_cpu.gpr[index] {
                        differences.push(format!(
                            "{}: original {:04X}, port {:04X}",
                            reg_name(*r),
                            original_cpu.gpr[index],
                            port_cpu.gpr[index]
                        ));
                    }
                }
            }
            Returns::CarryAndRegs(regs) => {
                let original = original_cpu.flags & x86::CF != 0;
                let ported = port_cpu.flags & x86::CF != 0;
                if original != ported {
                    differences.push(format!("carry: original {original}, port {ported}"));
                }
                for r in regs {
                    let index = gpr_index(*r);
                    if original_cpu.gpr[index] != port_cpu.gpr[index] {
                        differences.push(format!(
                            "{}: original {:04X}, port {:04X}",
                            reg_name(*r),
                            original_cpu.gpr[index],
                            port_cpu.gpr[index]
                        ));
                    }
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
            differences: if matches!(ran, Ran::Blocked) || drew {
                Vec::new()
            } else {
                differences
            },
            executed,
            drew,
            blocked: matches!(ran, Ran::Blocked),
            never_returns: false,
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
