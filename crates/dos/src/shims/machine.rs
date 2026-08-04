//! What a ported function is allowed to touch.
//!
//! The original's functions do not share one calling convention. Turbo C's own
//! code passes arguments on the stack and returns in AX or DX:AX; the graphics
//! library's helpers take arguments in registers and answer in a flag. A port
//! has to be able to reproduce whichever one its original used, so rather than
//! a signature per function, a port is handed the machine and reads what it
//! needs.
//!
//! What it is never handed is a segment. Every address here is linear, and the
//! shim resolves far pointers before the port sees them. Ports are not meant to
//! imitate segmented addressing in Rust -- they are meant to be the same logic
//! written against flat memory, which is usually simpler than the original.
//! Comparing two far pointers is the clearest case: the original normalises
//! both and compares in two halves, and the port is one `==` between linear
//! addresses.
//!
//! This is enforced rather than asked for. `Seg` and `FarPtr` live in the
//! interpreter crate, which this one does not depend on, so they are not in
//! scope here at all.

/// A general register, by the name the disassembly uses.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Reg {
    Ax,
    Cx,
    Dx,
    Bx,
    Bp,
    Si,
    Di,
}

/// A condition flag. Several helpers answer in one of these rather than in a
/// register.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Flag {
    Carry,
    Zero,
}

/// A reference to something the original stores a pointer to.
///
/// Opaque on purpose. A port may copy one, compare two, test one for null, and
/// ask the machine for the bytes it names -- and that is all. It cannot add to
/// one, take it apart, or construct one from a number, because the type gives
/// it no way to. That is what lets ports walk the original's own data
/// structures without segmented addressing reaching them: the representation
/// stays on the machine's side of the boundary.
///
/// It is deliberately the same shape as an arena index will be. When the
/// records stop being a linked list of far pointers and become a `Vec` with
/// identifiers, this type is what the identifiers replace, and the code that
/// walks them does not change.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct Ref(u32);

impl Ref {
    /// Rebuild a reference from what the machine stored. Only the shim has any
    /// business calling this -- it is how the machine's own spelling of a
    /// pointer gets carried across the boundary and back unchanged.
    pub fn from_raw(raw: u32) -> Ref {
        Ref(raw)
    }

    /// The machine's spelling, for the shim to write back.
    pub fn raw(self) -> u32 {
        self.0
    }

    /// Whether this is the null the original's `or`-and-test looks for.
    pub fn is_null(self) -> bool {
        self.0 == 0
    }

    /// The same reference as an `Option`, for the places the original checks.
    ///
    /// Deliberately not how references arrive. The original dereferences a null
    /// pointer in at least one function -- writing four bytes to address zero
    /// -- and an `Option` that arrives already `None` would quietly turn that
    /// into doing nothing. Whether null is checked is a property of each
    /// function, so each port says it.
    pub fn non_null(self) -> Option<Ref> {
        (!self.is_null()).then_some(self)
    }
}

/// The machine, as a port sees it: registers, flags, and flat memory.
pub trait Machine {
    fn reg(&self, r: Reg) -> u16;
    fn set_reg(&mut self, r: Reg, value: u16);
    fn flag(&self, f: Flag) -> bool;
    fn set_flag(&mut self, f: Flag, value: bool);

    fn read8(&self, at: u32) -> u8;
    fn read16(&self, at: u32) -> u16;
    fn write8(&mut self, at: u32, value: u8);
    fn write16(&mut self, at: u32, value: u16);

    /// A word argument off the stack, counted from the first.
    fn arg16(&self, index: u16) -> u16;

    /// A pointer argument, resolved to a linear address.
    ///
    /// `None` where the original would have found a null pointer. The index
    /// counts words, so a pointer occupying the first two argument slots is
    /// `pointer_arg(0)` and the word after it is `arg16(2)`.
    fn pointer_arg(&self, index: u16) -> Option<u32>;

    /// Read a stored pointer, resolved to a linear address.
    fn read_pointer(&self, at: u32) -> Option<u32>;

    /// Read a stored reference. May be null; the caller decides whether that
    /// matters, because the original does not always check.
    fn read_ref(&self, at: u32) -> Ref;
    /// Store a reference where the original would store a pointer.
    fn write_ref(&mut self, at: u32, value: Ref);
    /// A reference passed as an argument.
    fn ref_arg(&self, index: u16) -> Ref;

    /// Replace a word argument in place.
    ///
    /// A function that fills in an argument it was given nought for is writing
    /// to its caller's stack, and the caller can read it back. The corridor
    /// digger does exactly this with the direction it rolls.
    fn write_arg16(&mut self, index: u16, value: u16);

    /// Replace a reference argument in place.
    ///
    /// Some of the original's loops keep their cursor in the caller's argument
    /// slot rather than a register, so the argument is left holding wherever
    /// the walk finished.
    fn write_ref_arg(&mut self, index: u16, value: Ref);

    /// Move a pointer argument along in place, by however many bytes a walk
    /// consumed.
    ///
    /// Some of the original's walks step the caller's own copy of the pointer
    /// rather than a register, so the argument is left pointing at where the
    /// walk stopped. That is visible to the caller, so a port has to do it --
    /// but *how* a pointer moves is the machine's business, which is why the
    /// port says how far and not how.
    fn advance_pointer_arg(&mut self, index: u16, bytes: u32);
    /// Return a reference the way the convention returns a pointer.
    fn set_ref_result(&mut self, value: Ref);
    /// The linear address of the bytes a reference names, for reading fields.
    fn bytes_of(&self, value: Ref) -> u32;
    /// The null reference, for a port that needs to store or return one.
    fn null_ref(&self) -> Ref {
        Ref(0)
    }
    /// A reference to a given address, in whatever spelling the machine uses.
    ///
    /// The pair of [`Machine::bytes_of`] -- together they let a port do pointer
    /// arithmetic as plain addition on a number, without ever seeing how a
    /// pointer is written down.
    fn ref_at(&self, linear: u32) -> Ref;
    /// A reference held in a register pair.
    fn ref_in(&self, segment: Reg, offset: Reg) -> Ref;

    /// A reference so many bytes past another, keeping its spelling.
    ///
    /// Unlike [`Machine::ref_at`] this does not renormalise, so a pointer
    /// derived from an argument comes back in the same terms the caller gave
    /// it -- which is what the original's pointer arithmetic on the offset
    /// alone amounts to.
    fn ref_plus(&self, base: Ref, bytes: u16) -> Ref;

    /// A reference spelled the way the original spells it: so many bytes past
    /// the start of the block that begins at `block`, given as a load-image
    /// offset.
    ///
    /// [`Machine::ref_at`] normalises, which names the same byte differently.
    /// That is fine for a pointer nobody keeps, but a function returning one
    /// its caller stores or compares has to hand back the same bytes.
    fn ref_within(&self, block: u32, offset: u16) -> Ref;

    /// Make a BIOS video request, the registers standing in for the arguments.
    ///
    /// Answers false when the handler has no implementation for it. An
    /// interrupt would surface that as a stop; a port has to be told, because
    /// otherwise it carries on with whatever the registers happened to hold --
    /// which is how two ports came to return to addresses made of leftovers.
    ///
    /// The one call the display adapter is reached through that is not a port
    /// write. Left as a request number rather than named operations because the
    /// program uses it as a passthrough -- one of its functions exists solely to
    /// forward whatever it was handed -- so there is no operation to name.
    fn bios_video(&mut self) -> bool;

    /// Whether a keystroke is waiting, as the console-status request reports it.
    fn key_waiting(&mut self) -> bool;

    /// The waiting keystroke without consuming it. Zero when none is waiting.
    fn take_key_peek(&mut self) -> u16;

    /// Take the next keystroke, or ask to be called again when one arrives.
    ///
    /// A port cannot block, and pretending to would freeze the machine that is
    /// meant to be feeding it keys. `None` means the call has not happened:
    /// nothing is returned, the instruction pointer stays where it was, and the
    /// function is entered again once a key is queued -- which is what the
    /// original's blocking read amounts to from outside.
    fn take_key(&mut self) -> Option<u16>;

    /// Call whatever a pointer names, and come back when it returns.
    ///
    /// The graphics driver is reached this way and almost nowhere else: a fixed
    /// slot holds its entry point and everything goes through it. A port that
    /// could not do this could not be written for any of the thirty-odd
    /// functions that dispatch through that slot.
    ///
    /// What gets called may itself be ported or still emulated -- the port does
    /// not know and does not need to, which is what lets the two halves of a
    /// half-finished port call each other.
    /// `data` is the block the callee will find its own state through; the
    /// graphics driver keeps everything there and would read rubbish without it.
    fn call_through(&mut self, target: Ref, data: Ref);

    /// Call the graphics driver on a caller-supplied alternate stack.
    ///
    /// Flood fill is the one GRAPH wrapper that does this. Before the far call
    /// it switches to `stack`, pushes the old SP and SS, and after the driver
    /// returns restores both. `frame_bytes` accounts for words the original
    /// wrapper had already saved below the hook-visible SP.
    ///
    /// The abandoned stack words retain `return_site`; they are observable
    /// memory after the call, so they cannot be replaced by an emulator-only
    /// return sentinel.
    fn call_through_on_stack(
        &mut self,
        target: Ref,
        data: Ref,
        stack: Ref,
        frame_bytes: u16,
        return_site: Ref,
    );

    /// Put a reference where the graphics driver expects a buffer.
    ///
    /// The driver takes one in a fixed register pair, which is the one place a
    /// port has to hand over a whole pointer rather than an address.
    fn set_buffer(&mut self, value: Ref);

    /// The words this port keeps between waiting re-entries.
    ///
    /// Empty on a call's first entry. A port that acts and then waits writes
    /// what it has already done here before waiting, reads it back when the
    /// next key re-enters it, and clears it when the call's work completes --
    /// so re-entry resumes instead of repeating. Purely the port's own; the
    /// machine never interprets it.
    fn state(&mut self) -> &mut Vec<u16>;

    /// Charge this call exactly this many instructions instead of the
    /// function's declared constant.
    ///
    /// The clock is the instruction counter, so a function whose paths differ
    /// in length cannot be charged one constant without the clock drifting
    /// from the original's -- and the game reads that clock. A port that knows
    /// which path it took declares the exact price of that path: the
    /// function's own instructions only, since everything reached through
    /// `call_with` retires its instructions as it runs.
    fn set_cost(&mut self, _instructions: u64) {}

    /// What the driver left in its buffer register pair.
    fn buffer(&self) -> Ref;

    /// Call what a pointer names, handing it arguments, and answer what it
    /// returns in AX.
    ///
    /// The arguments go on the stack in the order the convention wants and are
    /// removed afterwards, so the port passes a list of values and never sees a
    /// stack. What is called may be ported or still emulated.
    ///
    /// Where an argument is itself the result of a call, Turbo C leaves the
    /// arguments already pushed where they are, calls, pushes the result on top
    /// and cleans up once at the end -- so the inner call appears to run with
    /// the outer call's half-built argument list beneath it. That looks like it
    /// needs pushing, calling and dropping as separate steps, and it does not:
    /// the functions called that way in this program take no arguments at all
    /// and ignore what is beneath them. Asking them in the original's order and
    /// then making one ordinary call is equivalent, and MAJIK+0x36F9C agrees
    /// with the original that way.
    fn call_with(&mut self, target: Ref, arguments: &[u16]) -> u16;

    /// Call what a pointer names, leaving the arguments for it to remove.
    ///
    /// Some of the runtime's own routines clean up their caller's arguments
    /// instead of the other way round; a caller of one of those pushes and then
    /// does nothing. Using [`Machine::call_with`] for one would move the stack
    /// pointer twice.
    fn call_leaving_arguments(&mut self, target: Ref, arguments: &[u16]) -> u16;

    /// Where an argument sits, rather than what it holds.
    ///
    /// Needed by the handful of functions that pass a pointer into their own
    /// frame: an argument taken by reference so a callee can advance it, or a
    /// list of further arguments, which is simply the address of the first one
    /// not named. Take these before pushing anything, since pushing moves the
    /// stack pointer this is measured from.
    fn argument_address(&self, index: u16) -> Ref;

    /// Let time pass, without spending it.
    ///
    /// A ported call is normally charged a fixed number of instructions, which
    /// suits a function whose cost does not depend on its arguments. It does not
    /// suit the ones whose entire product is elapsed time: the original spins,
    /// and a port that returns immediately would make every wait the same
    /// length. Such a port says how long it took instead.
    ///
    /// Counted in milliseconds because that is what the callers ask for, and
    /// converted here -- how many instructions stand for a millisecond is the
    /// machine's business and changes with the speed setting.
    fn spend_milliseconds(&mut self, milliseconds: u16);

    /// Charge instructions now, in the middle of the call, rather than at its
    /// return.
    ///
    /// [`Machine::set_cost`] charges when the call returns, which is right for
    /// everything except a function that reads the clock partway through its
    /// own work: the original's timer reads see the instructions spent before
    /// them, so a port has to spend those at the same point or a tick lands on
    /// the wrong side of the read. Whatever is spent here must be left out of
    /// the final `set_cost`, or it is charged twice.
    fn spend_instructions(&mut self, _instructions: u64) {}

    /// Call something entered by near call, handing it arguments.
    ///
    /// The graphics driver's internals return with `ret` rather than `retf`, so
    /// [`Machine::call_with`] cannot reach them -- it stacks four bytes of return
    /// address where two are expected. Otherwise the same: arguments go on in
    /// order and come off afterwards.
    fn call_near_with(&mut self, target: Ref, arguments: &[u16]) -> u16;

    /// Leave through the graphics dispatcher's frame instead of this call's
    /// own return address.
    ///
    /// The dispatcher at the head of the driver's code block reaches every
    /// operation vector by near call, with the caller's SI and DS saved
    /// beneath the return address and the far return beneath those. A vector
    /// that returns is handing the operation on -- the dispatcher's tail
    /// forwards it to the chained device driver -- while one that has finished
    /// the operation leaves through the shared exit (0A55:00A3), which
    /// discards the near return address, restores SI and DS, and returns far
    /// to the wrapper that called the dispatcher. A port says the same thing
    /// by calling this before returning, and the machine performs that
    /// unwinding in place of the ordinary return.
    ///
    /// Only meaningful for a function listed in `DRIVER_FRAME_EXITS`: the
    /// shadow check has to know to watch for the far exit as well as the
    /// near return, and the list is what tells it.
    fn exit_driver_frame(&mut self);

    /// End the DOS process with the low byte of `code`.
    ///
    /// A port must be able to express a callee such as Turbo C's `exit`
    /// without returning through a stack frame the original never returned
    /// through. This is process control, not a simulated interrupt, so callers
    /// do not need to know which DOS service implemented it.
    fn terminate(&mut self, code: u16);

    /// Somewhere to build a temporary, valid until the port returns.
    ///
    /// The originals build these on their own stack, below the frame, where the
    /// space is dead the moment they return -- which is exactly why the
    /// comparison already ignores it. A port that needs to hand a buffer to the
    /// driver gets the same kind of space rather than pretending it does not
    /// need one.
    fn scratch(&mut self, bytes: u16) -> Ref;

    /// A reference to the start of the block whose number is stored at `at`.
    ///
    /// For the few places that keep a bare block number rather than a whole
    /// pointer. What a block number *is* stays on the machine's side.
    fn block_at(&self, at: u32) -> Ref;

    /// The linear base of the block a *stack argument* names as a segment.
    ///
    /// The companion of [`Machine::segment_base`], for the handful of routines
    /// that are passed a bare block number rather than a whole pointer. The
    /// shift stays here as it does everywhere else.
    fn segment_arg_base(&self, index: u16) -> u32;

    /// The linear address a register names as a segment.
    ///
    /// For the few routines that take a bare segment rather than a whole
    /// pointer. The shift stays on the machine's side, as it does everywhere
    /// else.
    fn segment_base(&self, r: Reg) -> u32;

    /// Write `count` bytes starting at `from` to an open handle.
    ///
    /// Named for the operation rather than for the interrupt that performs it.
    /// That matters beyond taste: when the interpreter goes, these become real
    /// file and console writes, and a port that had said "interrupt 33,
    /// function 64" would have to be rewritten where one that says "write" does
    /// not. Handles one and two are the console.
    fn dos_write(&mut self, handle: u16, from: u32, count: u16);

    /// Open a file by name, answering a handle or an error in the carry flag.
    fn dos_open(&mut self, name_at: u32, writable: bool);

    /// Open a file whose name the port has built rather than found in memory.
    ///
    /// The original assembles such names in a buffer on its own stack, which is
    /// gone by the time it returns and so is not part of what it does. Building
    /// the name here instead of imitating the buffer keeps the port saying what
    /// it means, and is what the file layer will want when the interpreter goes.
    fn dos_open_named(&mut self, name: &str, writable: bool);

    /// Read a terminated string out of flat memory.
    fn read_string(&self, at: u32) -> String;

    /// Move a file's position, from the start, the current place, or the end.
    fn dos_seek(&mut self, handle: u16, offset: i32, whence: u8);

    /// Read from a file into memory. A short read is the end of the file and
    /// not a failure; the count is what says so.
    fn dos_read(&mut self, handle: u16, into: u32, want: u16);

    /// The timer tick count, and whether midnight has passed since it was last
    /// asked. The BIOS clears that flag on being read, so only the first ask
    /// after midnight sees it.
    fn timer_ticks(&mut self) -> (u32, bool);

    /// The date, as year, month, day and day of the week.
    fn dos_date(&mut self) -> (u16, u8, u8, u8);
    /// The time, to hundredths.
    fn dos_time(&mut self) -> (u8, u8, u8, u8);
    /// The handler an interrupt vectors to.
    fn dos_vector(&mut self, vector: u8) -> Ref;
    /// Point an interrupt at a handler.
    fn dos_set_vector(&mut self, vector: u8, handler: Ref);

    /// Close an open handle.
    fn dos_close(&mut self, handle: u16);

    /// Read a hardware port. The speaker and the timer are reached this way and
    /// nowhere else, so a port that drives them has to be able to say so.
    fn port_in(&mut self, port: u16) -> u8;
    fn port_out(&mut self, port: u16, value: u8);

    /// Turn an offset within the program's load image into a linear address.
    ///
    /// Statically allocated data is named this way: by where it sits in the
    /// file, which does not depend on where the program was loaded.
    fn image(&self, image_offset: u32) -> u32;

    /// Linear base of the data the caller had addressable.
    ///
    /// Only for functions that inherit it rather than loading their own, which
    /// is how the graphics library's helpers reach their state.
    fn data(&self) -> u32;
}

/// Read a word as the signed value the original's comparisons treat it as.
pub fn signed(value: u16) -> i16 {
    value as i16
}
