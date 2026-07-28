//! The 8086 core: register file, `mod reg r/m` decoding, and the opcode map.

use crate::alu::{self, has, set_flag, sext8, W};
use crate::{linear, normalize_flags, Bus, AF, CF, DF, IF, OF, PF, SF, TF, ZF};

// General-purpose registers, in Intel encoding order, so a `reg` field indexes
// this array directly.
pub const AX: usize = 0;
pub const CX: usize = 1;
pub const DX: usize = 2;
pub const BX: usize = 3;
pub const SP: usize = 4;
pub const BP: usize = 5;
pub const SI: usize = 6;
pub const DI: usize = 7;

// Segment registers, likewise in `sreg` encoding order.
pub const ES: usize = 0;
pub const CS: usize = 1;
pub const SS: usize = 2;
pub const DS: usize = 3;

/// A run of prefixes longer than this is not code. Real silicon would keep
/// consuming them; we stop and report, because in practice it means we have
/// jumped into data and want to know immediately rather than spin.
const MAX_PREFIXES: usize = 16;

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
enum Rep {
    /// `F3` — REP / REPE / REPZ.
    Equal,
    /// `F2` — REPNE / REPNZ.
    NotEqual,
}

/// Where an instruction's `r/m` operand lives.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
enum Loc {
    /// Register file index. Whether it names a byte or word register depends
    /// on the operand width the instruction was decoded with.
    Reg(u8),
    /// A resolved `seg:off` pair. Kept unresolved rather than as a linear
    /// address so word accesses can reproduce the 8086's offset wraparound.
    Mem(u16, u16),
}

/// Why the interpreter stopped.
///
/// There is exactly one variant on purpose: anything the interpreter does not
/// understand must surface with enough context to look it up in the binary, not
/// degrade into approximate execution.
#[derive(Clone, PartialEq, Eq, Debug)]
pub enum StepError {
    UnsupportedOpcode {
        cs: u16,
        ip: u16,
        opcode: u8,
        modrm_reg: Option<u8>,
    },
}

impl std::fmt::Display for StepError {
    fn fmt(&self, out: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            StepError::UnsupportedOpcode {
                cs,
                ip,
                opcode,
                modrm_reg,
            } => match modrm_reg {
                Some(r) => write!(
                    out,
                    "unsupported opcode {opcode:02X}/{r} at {cs:04X}:{ip:04X}"
                ),
                None => write!(out, "unsupported opcode {opcode:02X} at {cs:04X}:{ip:04X}"),
            },
        }
    }
}

impl std::error::Error for StepError {}

/// A call the program made, recorded for analysis.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct CallEvent {
    /// Entry point of the callee.
    pub target: (u16, u16),
    /// Where it was called from.
    pub from: (u16, u16),
    /// Far calls stack a segment as well as an offset, which changes where a
    /// hooked implementation finds its arguments.
    pub far: bool,
}

#[derive(Clone, PartialEq, Eq, Debug)]
pub struct Cpu {
    pub gpr: [u16; 8],
    pub seg: [u16; 4],
    pub ip: u16,
    pub flags: u16,
    /// Set by HLT. Only an interrupt clears it.
    pub halted: bool,
    /// Diagnostic: record every call made. Off by default; it costs a push
    /// per call and unbounded memory.
    pub log_calls: bool,
    pub calls: Vec<CallEvent>,
}

impl Default for Cpu {
    fn default() -> Self {
        Cpu::new()
    }
}

impl Cpu {
    pub fn new() -> Cpu {
        Cpu {
            gpr: [0; 8],
            seg: [0; 4],
            ip: 0,
            flags: normalize_flags(0),
            halted: false,
            log_calls: false,
            calls: Vec::new(),
        }
    }

    // ---- register access -------------------------------------------------

    #[inline]
    pub fn reg16(&self, i: usize) -> u16 {
        self.gpr[i]
    }

    #[inline]
    pub fn set_reg16(&mut self, i: usize, v: u16) {
        self.gpr[i] = v;
    }

    /// Byte registers: 0-3 are AL/CL/DL/BL, 4-7 are AH/CH/DH/BH.
    #[inline]
    pub fn reg8(&self, i: usize) -> u8 {
        if i < 4 {
            self.gpr[i] as u8
        } else {
            (self.gpr[i - 4] >> 8) as u8
        }
    }

    #[inline]
    pub fn set_reg8(&mut self, i: usize, v: u8) {
        if i < 4 {
            self.gpr[i] = (self.gpr[i] & 0xFF00) | v as u16;
        } else {
            self.gpr[i - 4] = (self.gpr[i - 4] & 0x00FF) | ((v as u16) << 8);
        }
    }

    // ---- memory ----------------------------------------------------------

    #[inline]
    fn read8_at<B: Bus>(&self, bus: &mut B, seg: u16, off: u16) -> u8 {
        bus.read8(linear(seg, off))
    }

    /// A word straddling the end of a segment wraps to that segment's offset
    /// zero, because the 8086 adds within 16 bits before reaching the address
    /// adder. Computing each byte's linear address separately reproduces it.
    #[inline]
    fn read16_at<B: Bus>(&self, bus: &mut B, seg: u16, off: u16) -> u16 {
        let lo = bus.read8(linear(seg, off)) as u16;
        let hi = bus.read8(linear(seg, off.wrapping_add(1))) as u16;
        lo | (hi << 8)
    }

    #[inline]
    fn write8_at<B: Bus>(&self, bus: &mut B, seg: u16, off: u16, v: u8) {
        bus.write8(linear(seg, off), v);
    }

    #[inline]
    fn write16_at<B: Bus>(&self, bus: &mut B, seg: u16, off: u16, v: u16) {
        bus.write8(linear(seg, off), v as u8);
        bus.write8(linear(seg, off.wrapping_add(1)), (v >> 8) as u8);
    }

    // ---- instruction fetch ----------------------------------------------

    #[inline]
    fn fetch8<B: Bus>(&mut self, bus: &mut B) -> u8 {
        let b = self.read8_at(bus, self.seg[CS], self.ip);
        self.ip = self.ip.wrapping_add(1);
        b
    }

    #[inline]
    fn fetch16<B: Bus>(&mut self, bus: &mut B) -> u16 {
        let lo = self.fetch8(bus) as u16;
        let hi = self.fetch8(bus) as u16;
        lo | (hi << 8)
    }

    // ---- stack -----------------------------------------------------------

    fn push16<B: Bus>(&mut self, bus: &mut B, v: u16) {
        self.gpr[SP] = self.gpr[SP].wrapping_sub(2);
        let (ss, sp) = (self.seg[SS], self.gpr[SP]);
        self.write16_at(bus, ss, sp, v);
    }

    /// PUSH from a decoded operand.
    ///
    /// The 8086 decrements SP *before* reading the source, which is why
    /// `push sp` stores the already-decremented value while every later x86
    /// stores the original. Ordering it correctly here means the quirk falls
    /// out on its own instead of needing a special case at each call site.
    fn push_from<B: Bus>(&mut self, bus: &mut B, loc: Loc) {
        self.gpr[SP] = self.gpr[SP].wrapping_sub(2);
        let v = self.read_loc(bus, W::W, loc) as u16;
        let (ss, sp) = (self.seg[SS], self.gpr[SP]);
        self.write16_at(bus, ss, sp, v);
    }

    fn pop16<B: Bus>(&mut self, bus: &mut B) -> u16 {
        let (ss, sp) = (self.seg[SS], self.gpr[SP]);
        let v = self.read16_at(bus, ss, sp);
        self.gpr[SP] = self.gpr[SP].wrapping_add(2);
        v
    }

    // ---- mod reg r/m -----------------------------------------------------

    /// Decode a `mod reg r/m` byte, returning the middle `reg` field and the
    /// location the `r/m` field names.
    fn modrm<B: Bus>(&mut self, bus: &mut B, over: Option<usize>) -> (u8, Loc) {
        let m = self.fetch8(bus);
        let md = m >> 6;
        let reg = (m >> 3) & 7;
        let rm = m & 7;

        if md == 3 {
            return (reg, Loc::Reg(rm));
        }

        // Addressing modes built on BP default to the stack segment; every
        // other mode defaults to data.
        let (base, default_seg) = match rm {
            0 => (self.gpr[BX].wrapping_add(self.gpr[SI]), DS),
            1 => (self.gpr[BX].wrapping_add(self.gpr[DI]), DS),
            2 => (self.gpr[BP].wrapping_add(self.gpr[SI]), SS),
            3 => (self.gpr[BP].wrapping_add(self.gpr[DI]), SS),
            4 => (self.gpr[SI], DS),
            5 => (self.gpr[DI], DS),
            6 => {
                if md == 0 {
                    // The one mode with no base register: a bare displacement.
                    (0, DS)
                } else {
                    (self.gpr[BP], SS)
                }
            }
            _ => (self.gpr[BX], DS),
        };

        let disp = match md {
            0 if rm == 6 => self.fetch16(bus),
            0 => 0,
            1 => sext8(self.fetch8(bus)),
            _ => self.fetch16(bus),
        };

        let seg = self.seg[over.unwrap_or(default_seg)];
        (reg, Loc::Mem(seg, base.wrapping_add(disp)))
    }

    fn read_loc<B: Bus>(&mut self, bus: &mut B, w: W, loc: Loc) -> u32 {
        match (w, loc) {
            (W::B, Loc::Reg(i)) => self.reg8(i as usize) as u32,
            (W::W, Loc::Reg(i)) => self.reg16(i as usize) as u32,
            (W::B, Loc::Mem(s, o)) => self.read8_at(bus, s, o) as u32,
            (W::W, Loc::Mem(s, o)) => self.read16_at(bus, s, o) as u32,
        }
    }

    fn write_loc<B: Bus>(&mut self, bus: &mut B, w: W, loc: Loc, v: u32) {
        match (w, loc) {
            (W::B, Loc::Reg(i)) => self.set_reg8(i as usize, v as u8),
            (W::W, Loc::Reg(i)) => self.set_reg16(i as usize, v as u16),
            (W::B, Loc::Mem(s, o)) => self.write8_at(bus, s, o, v as u8),
            (W::W, Loc::Mem(s, o)) => self.write16_at(bus, s, o, v as u16),
        }
    }

    // ---- interrupts ------------------------------------------------------

    /// Take an interrupt: stack FLAGS/CS/IP, then vector through the table at
    /// physical zero. TF is cleared so a handler does not single-step itself.
    pub fn interrupt<B: Bus>(&mut self, bus: &mut B, vector: u8) {
        let flags = self.flags;
        self.push16(bus, flags);
        let cs = self.seg[CS];
        self.push16(bus, cs);
        let ip = self.ip;
        self.push16(bus, ip);
        self.flags &= !(IF | TF);
        let base = (vector as u32) * 4;
        self.ip = (bus.read8(base) as u16) | ((bus.read8(base + 1) as u16) << 8);
        self.seg[CS] = (bus.read8(base + 2) as u16) | ((bus.read8(base + 3) as u16) << 8);
        self.halted = false;
    }

    // ---- execution -------------------------------------------------------

    /// Execute one instruction, including any prefixes and the full repetition
    /// of a `REP`-prefixed string operation.
    pub fn step<B: Bus>(&mut self, bus: &mut B) -> Result<(), StepError> {
        if self.halted {
            return Ok(());
        }

        let entry_ip = self.ip;
        let mut over: Option<usize> = None;
        let mut rep: Option<Rep> = None;

        let mut prefixes = 0;
        let opcode = loop {
            let b = self.fetch8(bus);
            let is_prefix = match b {
                0x26 => {
                    over = Some(ES);
                    true
                }
                0x2E => {
                    over = Some(CS);
                    true
                }
                0x36 => {
                    over = Some(SS);
                    true
                }
                0x3E => {
                    over = Some(DS);
                    true
                }
                // LOCK has no observable effect on a single-master model.
                // F1 is an undocumented encoding of it.
                0xF0 | 0xF1 => true,
                0xF2 => {
                    rep = Some(Rep::NotEqual);
                    true
                }
                0xF3 => {
                    rep = Some(Rep::Equal);
                    true
                }
                _ => false,
            };
            if !is_prefix {
                break b;
            }
            prefixes += 1;
            if prefixes > MAX_PREFIXES {
                return Err(StepError::UnsupportedOpcode {
                    cs: self.seg[CS],
                    ip: entry_ip,
                    opcode: b,
                    modrm_reg: None,
                });
            }
        };

        // The 8086 leaves the top of several opcode rows unmapped and aliases
        // them onto the row below. Normalising here keeps the map honest
        // instead of duplicating arms.
        let opcode = match opcode {
            0x60..=0x6F => opcode + 0x10, // alias of the Jcc row at 0x70
            0xC0 => 0xC2,
            0xC1 => 0xC3,
            0xC8 => 0xCA,
            0xC9 => 0xCB,
            other => other,
        };

        self.exec(bus, opcode, over, rep, entry_ip)
    }

    fn exec<B: Bus>(
        &mut self,
        bus: &mut B,
        opcode: u8,
        over: Option<usize>,
        rep: Option<Rep>,
        entry_ip: u16,
    ) -> Result<(), StepError> {
        match opcode {
            // ---- ALU rows: ADD OR ADC SBB AND SUB XOR CMP -----------------
            0x00..=0x05
            | 0x08..=0x0D
            | 0x10..=0x15
            | 0x18..=0x1D
            | 0x20..=0x25
            | 0x28..=0x2D
            | 0x30..=0x35
            | 0x38..=0x3D => {
                let op = opcode >> 3; // which of the eight operations
                let form = opcode & 7; // direction / width / accumulator form
                let w = if form & 1 == 0 { W::B } else { W::W };

                match form {
                    // r/m, reg
                    0 | 1 => {
                        let (reg, loc) = self.modrm(bus, over);
                        let a = self.read_loc(bus, w, loc);
                        let b = self.read_loc(bus, w, Loc::Reg(reg));
                        let r = self.alu_op(op, a, b, w);
                        if op != 7 {
                            self.write_loc(bus, w, loc, r);
                        }
                    }
                    // reg, r/m
                    2 | 3 => {
                        let (reg, loc) = self.modrm(bus, over);
                        let a = self.read_loc(bus, w, Loc::Reg(reg));
                        let b = self.read_loc(bus, w, loc);
                        let r = self.alu_op(op, a, b, w);
                        if op != 7 {
                            self.write_loc(bus, w, Loc::Reg(reg), r);
                        }
                    }
                    // accumulator, immediate
                    _ => {
                        let b = match w {
                            W::B => self.fetch8(bus) as u32,
                            W::W => self.fetch16(bus) as u32,
                        };
                        let a = self.read_loc(bus, w, Loc::Reg(AX as u8));
                        let r = self.alu_op(op, a, b, w);
                        if op != 7 {
                            self.write_loc(bus, w, Loc::Reg(AX as u8), r);
                        }
                    }
                }
            }

            // ---- segment register push/pop -------------------------------
            0x06 => self.push_seg(bus, ES),
            0x07 => self.pop_seg(bus, ES),
            0x0E => self.push_seg(bus, CS),
            // POP CS exists on the 8086 and was removed from later parts. The
            // game should never do it, but the hardware vectors test it.
            0x0F => self.pop_seg(bus, CS),
            0x16 => self.push_seg(bus, SS),
            0x17 => self.pop_seg(bus, SS),
            0x1E => self.push_seg(bus, DS),
            0x1F => self.pop_seg(bus, DS),

            // ---- decimal and ASCII adjust --------------------------------
            0x27 => self.daa(),
            0x2F => self.das(),
            0x37 => self.aaa(),
            0x3F => self.aas(),

            // ---- INC / DEC r16 -------------------------------------------
            0x40..=0x47 => {
                let i = (opcode & 7) as usize;
                let v = alu::inc(self.gpr[i] as u32, W::W, &mut self.flags);
                self.gpr[i] = v as u16;
            }
            0x48..=0x4F => {
                let i = (opcode & 7) as usize;
                let v = alu::dec(self.gpr[i] as u32, W::W, &mut self.flags);
                self.gpr[i] = v as u16;
            }

            // ---- PUSH / POP r16 ------------------------------------------
            0x50..=0x57 => self.push_from(bus, Loc::Reg(opcode & 7)),
            0x58..=0x5F => {
                let v = self.pop16(bus);
                self.gpr[(opcode & 7) as usize] = v;
            }

            // ---- conditional jumps ---------------------------------------
            0x70..=0x7F => {
                let disp = sext8(self.fetch8(bus));
                if self.condition(opcode & 0x0F) {
                    self.ip = self.ip.wrapping_add(disp);
                }
            }

            // ---- group 1: ALU r/m, immediate -----------------------------
            0x80..=0x83 => {
                let w = if opcode & 1 == 0 { W::B } else { W::W };
                let (op, loc) = self.modrm(bus, over);
                let imm = match opcode {
                    0x80 | 0x82 => self.fetch8(bus) as u32,
                    0x81 => self.fetch16(bus) as u32,
                    // 0x83 sign-extends its byte immediate to the full width.
                    _ => sext8(self.fetch8(bus)) as u32,
                };
                let a = self.read_loc(bus, w, loc);
                let r = self.alu_op(op, a, imm, w);
                if op != 7 {
                    self.write_loc(bus, w, loc, r);
                }
            }

            // ---- TEST / XCHG / MOV r/m ------------------------------------
            0x84 | 0x85 => {
                let w = if opcode & 1 == 0 { W::B } else { W::W };
                let (reg, loc) = self.modrm(bus, over);
                let a = self.read_loc(bus, w, loc);
                let b = self.read_loc(bus, w, Loc::Reg(reg));
                alu::logic(a & b, w, &mut self.flags);
            }
            0x86 | 0x87 => {
                let w = if opcode & 1 == 0 { W::B } else { W::W };
                let (reg, loc) = self.modrm(bus, over);
                let a = self.read_loc(bus, w, loc);
                let b = self.read_loc(bus, w, Loc::Reg(reg));
                self.write_loc(bus, w, loc, b);
                self.write_loc(bus, w, Loc::Reg(reg), a);
            }
            0x88..=0x8B => {
                let w = if opcode & 1 == 0 { W::B } else { W::W };
                let (reg, loc) = self.modrm(bus, over);
                if opcode & 2 == 0 {
                    let v = self.read_loc(bus, w, Loc::Reg(reg));
                    self.write_loc(bus, w, loc, v);
                } else {
                    let v = self.read_loc(bus, w, loc);
                    self.write_loc(bus, w, Loc::Reg(reg), v);
                }
            }

            // ---- segment register moves and LEA ---------------------------
            0x8C => {
                let (reg, loc) = self.modrm(bus, over);
                let v = self.seg[(reg & 3) as usize] as u32;
                self.write_loc(bus, W::W, loc, v);
            }
            0x8D => {
                // LEA wants the address, not its contents.
                let (reg, loc) = self.modrm(bus, over);
                let off = match loc {
                    Loc::Mem(_, o) => o,
                    // `lea reg, reg` is not encodable; hardware yields junk.
                    Loc::Reg(_) => 0,
                };
                self.set_reg16(reg as usize, off);
            }
            0x8E => {
                let (reg, loc) = self.modrm(bus, over);
                let v = self.read_loc(bus, W::W, loc) as u16;
                self.seg[(reg & 3) as usize] = v;
            }
            0x8F => {
                let (_, loc) = self.modrm(bus, over);
                let v = self.pop16(bus) as u32;
                self.write_loc(bus, W::W, loc, v);
            }

            // ---- XCHG AX, r16 (0x90 is NOP, i.e. XCHG AX, AX) -------------
            0x90..=0x97 => {
                let i = (opcode & 7) as usize;
                self.gpr.swap(AX, i);
            }

            // ---- sign extension -------------------------------------------
            0x98 => {
                let al = self.reg8(0);
                self.gpr[AX] = sext8(al);
            }
            0x99 => {
                self.gpr[DX] = if self.gpr[AX] & 0x8000 != 0 {
                    0xFFFF
                } else {
                    0
                };
            }

            // ---- far call, flags, string moves ----------------------------
            0x9A => {
                let off = self.fetch16(bus);
                let seg = self.fetch16(bus);
                let cs = self.seg[CS];
                self.push16(bus, cs);
                let ip = self.ip;
                self.push16(bus, ip);
                self.record_call((seg, off), (cs, entry_ip), true);
                self.seg[CS] = seg;
                self.ip = off;
            }
            // WAIT: nothing to wait for without a coprocessor.
            0x9B => {}
            0x9C => {
                let f = normalize_flags(self.flags);
                self.push16(bus, f);
            }
            0x9D => {
                let f = self.pop16(bus);
                self.flags = normalize_flags(f);
            }
            0x9E => {
                // SAHF loads only the low byte's arithmetic flags.
                let ah = self.reg8(4) as u16;
                self.flags =
                    normalize_flags((self.flags & 0xFF00) | (ah & (CF | PF | AF | ZF | SF)));
            }
            0x9F => {
                let low = (self.flags & (CF | PF | AF | ZF | SF)) as u8 | 0x02;
                self.set_reg8(4, low);
            }

            // ---- accumulator <-> direct memory -----------------------------
            0xA0..=0xA3 => {
                let w = if opcode & 1 == 0 { W::B } else { W::W };
                let off = self.fetch16(bus);
                let seg = self.seg[over.unwrap_or(DS)];
                let loc = Loc::Mem(seg, off);
                if opcode & 2 == 0 {
                    let v = self.read_loc(bus, w, loc);
                    self.write_loc(bus, w, Loc::Reg(AX as u8), v);
                } else {
                    let v = self.read_loc(bus, w, Loc::Reg(AX as u8));
                    self.write_loc(bus, w, loc, v);
                }
            }

            // ---- string operations -----------------------------------------
            0xA4..=0xA7 | 0xAA..=0xAF => self.string_op(bus, opcode, over, rep),

            // ---- TEST accumulator, immediate --------------------------------
            0xA8 | 0xA9 => {
                let w = if opcode & 1 == 0 { W::B } else { W::W };
                let imm = match w {
                    W::B => self.fetch8(bus) as u32,
                    W::W => self.fetch16(bus) as u32,
                };
                let a = self.read_loc(bus, w, Loc::Reg(AX as u8));
                alu::logic(a & imm, w, &mut self.flags);
            }

            // ---- MOV register, immediate -------------------------------------
            0xB0..=0xB7 => {
                let v = self.fetch8(bus);
                self.set_reg8((opcode & 7) as usize, v);
            }
            0xB8..=0xBF => {
                let v = self.fetch16(bus);
                self.set_reg16((opcode & 7) as usize, v);
            }

            // ---- returns ------------------------------------------------------
            0xC2 => {
                let n = self.fetch16(bus);
                self.ip = self.pop16(bus);
                self.gpr[SP] = self.gpr[SP].wrapping_add(n);
            }
            0xC3 => {
                self.ip = self.pop16(bus);
            }
            0xCA => {
                let n = self.fetch16(bus);
                self.ip = self.pop16(bus);
                self.seg[CS] = self.pop16(bus);
                self.gpr[SP] = self.gpr[SP].wrapping_add(n);
            }
            0xCB => {
                self.ip = self.pop16(bus);
                self.seg[CS] = self.pop16(bus);
            }

            // ---- load far pointer ------------------------------------------
            0xC4 | 0xC5 => {
                let (reg, loc) = self.modrm(bus, over);
                if let Loc::Mem(s, o) = loc {
                    let off = self.read16_at(bus, s, o);
                    let seg = self.read16_at(bus, s, o.wrapping_add(2));
                    self.set_reg16(reg as usize, off);
                    self.seg[if opcode == 0xC4 { ES } else { DS }] = seg;
                }
            }

            // ---- MOV r/m, immediate ------------------------------------------
            0xC6 | 0xC7 => {
                let w = if opcode == 0xC6 { W::B } else { W::W };
                let (_, loc) = self.modrm(bus, over);
                let v = match w {
                    W::B => self.fetch8(bus) as u32,
                    W::W => self.fetch16(bus) as u32,
                };
                self.write_loc(bus, w, loc, v);
            }

            // ---- interrupts ---------------------------------------------------
            0xCC => self.interrupt(bus, 3),
            0xCD => {
                let v = self.fetch8(bus);
                self.interrupt(bus, v);
            }
            0xCE => {
                if has(self.flags, OF) {
                    self.interrupt(bus, 4);
                }
            }
            0xCF => {
                self.ip = self.pop16(bus);
                self.seg[CS] = self.pop16(bus);
                let f = self.pop16(bus);
                self.flags = normalize_flags(f);
            }

            // ---- shifts and rotates ---------------------------------------------
            0xD0..=0xD3 => {
                let w = if opcode & 1 == 0 { W::B } else { W::W };
                let (op, loc) = self.modrm(bus, over);
                // D0/D1 shift by one; D2/D3 take the count from CL, and the
                // 8086 does *not* mask it to five bits the way a 186 does.
                let count = if opcode < 0xD2 {
                    1u32
                } else {
                    self.reg8(1) as u32
                };
                let v = self.read_loc(bus, w, loc);
                let r = self.shift_op(op, v, count, w);
                self.write_loc(bus, w, loc, r);
            }

            // ---- AAM / AAD / SALC / XLAT ------------------------------------------
            // The zero test below is the hardware's overflow condition, not a
            // guard against panicking, so `checked_div` would obscure it.
            #[allow(clippy::manual_checked_ops)]
            0xD4 => {
                let base = self.fetch8(bus);
                if base == 0 {
                    // AAM is a divide, so a zero base takes the divide's
                    // overflow path. Its dividend has no high half, leaving the
                    // pre-check comparison as 0 - 0 — which is the ZF|PF the
                    // hardware stacks.
                    alu::sub(0, 0, 0, W::B, &mut self.flags);
                    self.interrupt(bus, 0);
                } else {
                    let al = self.reg8(0);
                    self.set_reg8(4, al / base);
                    self.set_reg8(0, al % base);
                    let ax = self.gpr[AX] as u32;
                    alu::set_szp(&mut self.flags, ax & 0xFF, W::B);
                }
            }
            0xD5 => {
                let base = self.fetch8(bus);
                let al = self.reg8(0);
                let ah = self.reg8(4);
                let r = al.wrapping_add(ah.wrapping_mul(base));
                self.set_reg8(0, r);
                self.set_reg8(4, 0);
                alu::set_szp(&mut self.flags, r as u32, W::B);
            }
            // SALC: undocumented, sets AL to CF replicated across the byte.
            0xD6 => {
                let v = if has(self.flags, CF) { 0xFF } else { 0x00 };
                self.set_reg8(0, v);
            }
            0xD7 => {
                let seg = self.seg[over.unwrap_or(DS)];
                let off = self.gpr[BX].wrapping_add(self.reg8(0) as u16);
                let v = self.read8_at(bus, seg, off);
                self.set_reg8(0, v);
            }

            // ---- coprocessor escapes ------------------------------------------
            // No 8087 is installed, so these compute their effective address
            // and otherwise do nothing. MAJIK.EXE contains no floating point.
            0xD8..=0xDF => {
                let _ = self.modrm(bus, over);
            }

            // ---- loops ---------------------------------------------------------
            0xE0..=0xE3 => {
                let disp = sext8(self.fetch8(bus));
                let taken = match opcode {
                    0xE0 => {
                        self.gpr[CX] = self.gpr[CX].wrapping_sub(1);
                        self.gpr[CX] != 0 && !has(self.flags, ZF)
                    }
                    0xE1 => {
                        self.gpr[CX] = self.gpr[CX].wrapping_sub(1);
                        self.gpr[CX] != 0 && has(self.flags, ZF)
                    }
                    0xE2 => {
                        self.gpr[CX] = self.gpr[CX].wrapping_sub(1);
                        self.gpr[CX] != 0
                    }
                    _ => self.gpr[CX] == 0,
                };
                if taken {
                    self.ip = self.ip.wrapping_add(disp);
                }
            }

            // ---- port I/O --------------------------------------------------------
            0xE4 | 0xE5 => {
                let port = self.fetch8(bus) as u16;
                self.do_in(bus, port, if opcode == 0xE4 { W::B } else { W::W });
            }
            0xE6 | 0xE7 => {
                let port = self.fetch8(bus) as u16;
                self.do_out(bus, port, if opcode == 0xE6 { W::B } else { W::W });
            }
            0xEC | 0xED => {
                let port = self.gpr[DX];
                self.do_in(bus, port, if opcode == 0xEC { W::B } else { W::W });
            }
            0xEE | 0xEF => {
                let port = self.gpr[DX];
                self.do_out(bus, port, if opcode == 0xEE { W::B } else { W::W });
            }

            // ---- unconditional transfers ------------------------------------------
            0xE8 => {
                let disp = self.fetch16(bus);
                let ip = self.ip;
                self.push16(bus, ip);
                self.ip = self.ip.wrapping_add(disp);
                let (cs, target) = (self.seg[CS], self.ip);
                self.record_call((cs, target), (cs, entry_ip), false);
            }
            0xE9 => {
                let disp = self.fetch16(bus);
                self.ip = self.ip.wrapping_add(disp);
            }
            0xEA => {
                let off = self.fetch16(bus);
                let seg = self.fetch16(bus);
                self.ip = off;
                self.seg[CS] = seg;
            }
            0xEB => {
                let disp = sext8(self.fetch8(bus));
                self.ip = self.ip.wrapping_add(disp);
            }

            // ---- flag and halt control ----------------------------------------------
            0xF4 => self.halted = true,
            0xF5 => self.flags ^= CF,
            0xF8 => self.flags &= !CF,
            0xF9 => self.flags |= CF,
            0xFA => self.flags &= !IF,
            0xFB => self.flags |= IF,
            0xFC => self.flags &= !DF,
            0xFD => self.flags |= DF,

            // ---- group 3: TEST NOT NEG MUL IMUL DIV IDIV ------------------------------
            0xF6 | 0xF7 => {
                let w = if opcode == 0xF6 { W::B } else { W::W };
                let (op, loc) = self.modrm(bus, over);
                self.group3(bus, op, loc, w, rep);
            }

            // ---- group 4/5: INC DEC CALL JMP PUSH -------------------------------------
            0xFE | 0xFF => {
                let w = if opcode == 0xFE { W::B } else { W::W };
                let (op, loc) = self.modrm(bus, over);
                match op {
                    0 => {
                        let v = self.read_loc(bus, w, loc);
                        let r = alu::inc(v, w, &mut self.flags);
                        self.write_loc(bus, w, loc, r);
                    }
                    1 => {
                        let v = self.read_loc(bus, w, loc);
                        let r = alu::dec(v, w, &mut self.flags);
                        self.write_loc(bus, w, loc, r);
                    }
                    // The remaining forms are word-only; on 0xFE the hardware
                    // still decodes them, aliasing back to INC/DEC.
                    2 if w == W::W => {
                        let target = self.read_loc(bus, w, loc) as u16;
                        let ip = self.ip;
                        self.push16(bus, ip);
                        let cs = self.seg[CS];
                        self.record_call((cs, target), (cs, entry_ip), false);
                        self.ip = target;
                    }
                    3 if w == W::W => {
                        if let Loc::Mem(s, o) = loc {
                            let off = self.read16_at(bus, s, o);
                            let seg = self.read16_at(bus, s, o.wrapping_add(2));
                            let cs = self.seg[CS];
                            self.push16(bus, cs);
                            let ip = self.ip;
                            self.push16(bus, ip);
                            self.record_call((seg, off), (cs, entry_ip), true);
                            self.seg[CS] = seg;
                            self.ip = off;
                        }
                    }
                    4 if w == W::W => {
                        self.ip = self.read_loc(bus, w, loc) as u16;
                    }
                    5 if w == W::W => {
                        if let Loc::Mem(s, o) = loc {
                            let off = self.read16_at(bus, s, o);
                            let seg = self.read16_at(bus, s, o.wrapping_add(2));
                            self.seg[CS] = seg;
                            self.ip = off;
                        }
                    }
                    6 | 7 if w == W::W => self.push_from(bus, loc),
                    _ => {
                        return Err(StepError::UnsupportedOpcode {
                            cs: self.seg[CS],
                            ip: entry_ip,
                            opcode,
                            modrm_reg: Some(op),
                        })
                    }
                }
            }

            _ => {
                return Err(StepError::UnsupportedOpcode {
                    cs: self.seg[CS],
                    ip: entry_ip,
                    opcode,
                    modrm_reg: None,
                })
            }
        }

        Ok(())
    }

    // ---- helpers ----------------------------------------------------------

    fn record_call(&mut self, target: (u16, u16), from: (u16, u16), far: bool) {
        if self.log_calls {
            self.calls.push(CallEvent { target, from, far });
        }
    }

    fn push_seg<B: Bus>(&mut self, bus: &mut B, s: usize) {
        let v = self.seg[s];
        self.push16(bus, v);
    }

    fn pop_seg<B: Bus>(&mut self, bus: &mut B, s: usize) {
        let v = self.pop16(bus);
        self.seg[s] = v;
    }

    /// The eight ALU operations, indexed the way the opcode row encodes them.
    fn alu_op(&mut self, op: u8, a: u32, b: u32, w: W) -> u32 {
        let cf = if has(self.flags, CF) { 1 } else { 0 };
        match op {
            0 => alu::add(a, b, 0, w, &mut self.flags),
            1 => alu::logic(a | b, w, &mut self.flags),
            2 => alu::add(a, b, cf, w, &mut self.flags),
            3 => alu::sub(a, b, cf, w, &mut self.flags),
            4 => alu::logic(a & b, w, &mut self.flags),
            5 => alu::sub(a, b, 0, w, &mut self.flags),
            6 => alu::logic(a ^ b, w, &mut self.flags),
            // CMP: discards the result, keeps the flags.
            _ => alu::sub(a, b, 0, w, &mut self.flags),
        }
    }

    /// Condition codes for the Jcc row, in encoding order.
    fn condition(&self, cc: u8) -> bool {
        let f = self.flags;
        let (cf, pf, zf, sf, of) = (has(f, CF), has(f, PF), has(f, ZF), has(f, SF), has(f, OF));
        match cc {
            0x0 => of,
            0x1 => !of,
            0x2 => cf,
            0x3 => !cf,
            0x4 => zf,
            0x5 => !zf,
            0x6 => cf || zf,
            0x7 => !(cf || zf),
            0x8 => sf,
            0x9 => !sf,
            0xA => pf,
            0xB => !pf,
            0xC => sf != of,
            0xD => sf == of,
            0xE => zf || (sf != of),
            _ => !zf && (sf == of),
        }
    }

    fn do_in<B: Bus>(&mut self, bus: &mut B, port: u16, w: W) {
        match w {
            W::B => {
                let v = bus.in8(port);
                self.set_reg8(0, v);
            }
            W::W => {
                let lo = bus.in8(port) as u16;
                let hi = bus.in8(port.wrapping_add(1)) as u16;
                self.gpr[AX] = lo | (hi << 8);
            }
        }
    }

    fn do_out<B: Bus>(&mut self, bus: &mut B, port: u16, w: W) {
        match w {
            W::B => bus.out8(port, self.reg8(0)),
            W::W => {
                let v = self.gpr[AX];
                bus.out8(port, v as u8);
                bus.out8(port.wrapping_add(1), (v >> 8) as u8);
            }
        }
    }

    /// Shifts and rotates, applied one bit at a time.
    ///
    /// The 8086 microcode really does loop, recomputing CF and OF on every
    /// iteration, so multi-bit shifts leave overflow in a state that a
    /// closed-form implementation gets wrong. Doing it the slow way is what
    /// makes the hardware vectors pass.
    fn shift_op(&mut self, op: u8, mut v: u32, count: u32, w: W) -> u32 {
        // A zero count is architecturally a no-op, flags included.
        if count == 0 {
            return v;
        }

        let mask = w.mask();
        let msb = w.sign_bit();
        let bits = match w {
            W::B => 8,
            W::W => 16,
        };
        v &= mask;

        for _ in 0..count {
            let old_cf: u32 = if has(self.flags, CF) { 1 } else { 0 };
            match op {
                // ROL
                0 => {
                    let c = (v >> (bits - 1)) & 1;
                    v = ((v << 1) | c) & mask;
                    set_flag(&mut self.flags, CF, c != 0);
                    set_flag(&mut self.flags, OF, ((v >> (bits - 1)) & 1) ^ c != 0);
                }
                // ROR
                1 => {
                    let c = v & 1;
                    v = ((v >> 1) | (c << (bits - 1))) & mask;
                    set_flag(&mut self.flags, CF, c != 0);
                    let top = (v >> (bits - 1)) & 1;
                    let next = (v >> (bits - 2)) & 1;
                    set_flag(&mut self.flags, OF, top ^ next != 0);
                }
                // RCL
                2 => {
                    let c = (v >> (bits - 1)) & 1;
                    v = ((v << 1) | old_cf) & mask;
                    set_flag(&mut self.flags, CF, c != 0);
                    set_flag(&mut self.flags, OF, ((v >> (bits - 1)) & 1) ^ c != 0);
                }
                // RCR
                3 => {
                    let c = v & 1;
                    v = ((v >> 1) | (old_cf << (bits - 1))) & mask;
                    set_flag(&mut self.flags, CF, c != 0);
                    let top = (v >> (bits - 1)) & 1;
                    let next = (v >> (bits - 2)) & 1;
                    set_flag(&mut self.flags, OF, top ^ next != 0);
                }
                // SHL
                4 => {
                    let c = (v >> (bits - 1)) & 1;
                    v = (v << 1) & mask;
                    set_flag(&mut self.flags, CF, c != 0);
                    set_flag(&mut self.flags, OF, ((v & msb) != 0) ^ (c != 0));
                    alu::set_szp(&mut self.flags, v, w);
                }
                // SETMO / SETMOC: undocumented, and not a shift at all. The
                // 8086 decodes reg == 6 into a microcode path that forces the
                // operand to all ones and clears carry and overflow.
                6 => {
                    v = mask;
                    set_flag(&mut self.flags, CF, false);
                    set_flag(&mut self.flags, OF, false);
                    alu::set_szp(&mut self.flags, v, w);
                }
                // SHR
                5 => {
                    let c = v & 1;
                    // Overflow reports the sign bit the shift is about to lose.
                    set_flag(&mut self.flags, OF, v & msb != 0);
                    v >>= 1;
                    set_flag(&mut self.flags, CF, c != 0);
                    alu::set_szp(&mut self.flags, v, w);
                }
                // SAR
                _ => {
                    let c = v & 1;
                    v = ((v >> 1) | (v & msb)) & mask;
                    set_flag(&mut self.flags, CF, c != 0);
                    set_flag(&mut self.flags, OF, false);
                    alu::set_szp(&mut self.flags, v, w);
                }
            }
        }
        v
    }

    fn group3<B: Bus>(&mut self, bus: &mut B, op: u8, loc: Loc, w: W, rep: Option<Rep>) {
        match op {
            // TEST r/m, imm — reg 1 is an undocumented alias of reg 0.
            0 | 1 => {
                let imm = match w {
                    W::B => self.fetch8(bus) as u32,
                    W::W => self.fetch16(bus) as u32,
                };
                let a = self.read_loc(bus, w, loc);
                alu::logic(a & imm, w, &mut self.flags);
            }
            // NOT leaves every flag alone.
            2 => {
                let a = self.read_loc(bus, w, loc);
                self.write_loc(bus, w, loc, !a & w.mask());
            }
            // NEG is a subtract from zero, and borrows whenever the operand
            // was non-zero.
            3 => {
                let a = self.read_loc(bus, w, loc);
                let r = alu::sub(0, a, 0, w, &mut self.flags);
                self.write_loc(bus, w, loc, r);
            }
            4 => self.mul(bus, loc, w, false),
            5 => self.mul(bus, loc, w, true),
            6 => self.div(bus, loc, w, false, false),
            // A repeat prefix on IDIV is undocumented and reaches a microcode
            // path that negates the quotient. Unsigned DIV is untouched by it.
            _ => self.div(bus, loc, w, true, rep.is_some()),
        }
    }

    fn mul<B: Bus>(&mut self, bus: &mut B, loc: Loc, w: W, signed: bool) {
        let src = self.read_loc(bus, w, loc);
        match w {
            W::B => {
                let a = self.reg8(0);
                let product = if signed {
                    ((a as i8 as i16) * (src as u8 as i8 as i16)) as u16
                } else {
                    (a as u16) * (src as u16)
                };
                self.gpr[AX] = product;
                // Carry and overflow report whether the upper half carries
                // information the lower half does not already imply.
                let significant = if signed {
                    let lo = product as u8 as i8 as i16;
                    lo as u16 != product
                } else {
                    product & 0xFF00 != 0
                };
                set_flag(&mut self.flags, CF, significant);
                set_flag(&mut self.flags, OF, significant);
            }
            W::W => {
                let a = self.gpr[AX];
                let product: u32 = if signed {
                    ((a as i16 as i32) * (src as u16 as i16 as i32)) as u32
                } else {
                    (a as u32) * src
                };
                self.gpr[AX] = product as u16;
                self.gpr[DX] = (product >> 16) as u16;
                let significant = if signed {
                    let lo = product as u16 as i16 as i32;
                    lo as u32 != product
                } else {
                    product & 0xFFFF_0000 != 0
                };
                set_flag(&mut self.flags, CF, significant);
                set_flag(&mut self.flags, OF, significant);
            }
        }
    }

    /// DIV and IDIV.
    ///
    /// Overflow is detected the way the hardware does it rather than by
    /// checking the finished quotient. The 8086 compares the dividend's high
    /// half against the divisor before dividing at all, and when that
    /// comparison says the quotient cannot fit it raises INT 0 immediately —
    /// which is why the FLAGS word such a trap stacks is that comparison's
    /// result rather than the flags on entry. A zero divisor needs no separate
    /// case: every high half is `>=` zero, so it takes the same path.
    ///
    /// Both rules were derived from, and are exact against, every trapping
    /// vector in the hardware corpus for DIV and for IDIV's pre-check.
    fn div<B: Bus>(&mut self, bus: &mut B, loc: Loc, w: W, signed: bool, rep_negates: bool) {
        let src = self.read_loc(bus, w, loc);
        let bits = match w {
            W::B => 8u32,
            W::W => 16,
        };
        let mask = w.mask();
        let sign = w.sign_bit();
        let (full_mask, full_sign) = match w {
            W::B => (0xFFFFu32, 0x8000u32),
            W::W => (0xFFFF_FFFF, 0x8000_0000),
        };

        let dividend: u32 = match w {
            W::B => self.gpr[AX] as u32,
            W::W => ((self.gpr[DX] as u32) << 16) | self.gpr[AX] as u32,
        };

        // IDIV divides magnitudes and reapplies the signs afterwards, so both
        // forms share one unsigned core.
        let (magnitude, divisor, negate_quotient, negate_remainder) = if signed {
            let neg_dividend = dividend & full_sign != 0;
            let neg_divisor = src & sign != 0;
            (
                if neg_dividend {
                    dividend.wrapping_neg() & full_mask
                } else {
                    dividend
                },
                if neg_divisor {
                    src.wrapping_neg() & mask
                } else {
                    src
                },
                neg_dividend != neg_divisor,
                neg_dividend,
            )
        } else {
            (dividend, src, false, false)
        };

        let high = magnitude >> bits;
        alu::sub(high, divisor, 0, w, &mut self.flags);
        if high >= divisor {
            self.interrupt(bus, 0);
            return;
        }

        let quotient = magnitude / divisor;
        let remainder = magnitude % divisor;

        // The magnitude limit is the same whichever sign the result takes, so
        // IDIV can never yield the most negative value: a quotient of -128 (or
        // -32768) traps rather than being stored. Every corpus case reaching
        // exactly -128 traps on real silicon.
        //
        // This rejection happens in the sign-fixup stage, *after* the divide
        // core has run, so the flags it stacks come from that loop rather than
        // from the pre-check above. Replaying the loop is the only way to
        // recover them.
        if signed && quotient > sign - 1 {
            self.flags = cord_overflow_flags(high, magnitude & mask, divisor, w, self.flags);
            self.interrupt(bus, 0);
            return;
        }

        let quotient = if negate_quotient != rep_negates {
            quotient.wrapping_neg() & mask
        } else {
            quotient
        };
        let remainder = if negate_remainder {
            remainder.wrapping_neg() & mask
        } else {
            remainder
        };

        match w {
            W::B => {
                self.set_reg8(0, quotient as u8);
                self.set_reg8(4, remainder as u8);
            }
            W::W => {
                self.gpr[AX] = quotient as u16;
                self.gpr[DX] = remainder as u16;
            }
        }
    }

    fn string_op<B: Bus>(
        &mut self,
        bus: &mut B,
        opcode: u8,
        over: Option<usize>,
        rep: Option<Rep>,
    ) {
        let w = if opcode & 1 == 0 { W::B } else { W::W };
        let delta = if has(self.flags, DF) {
            (!(w.bytes())).wrapping_add(1) // -1 or -2
        } else {
            w.bytes()
        };
        // The source operand honours a segment override; the destination is
        // wired to ES and cannot be overridden.
        let src_seg = self.seg[over.unwrap_or(DS)];
        let es = self.seg[ES];
        // Only the comparison forms consult ZF to decide whether to continue.
        let compares = matches!(opcode, 0xA6 | 0xA7 | 0xAE | 0xAF);

        loop {
            if rep.is_some() && self.gpr[CX] == 0 {
                break;
            }

            match opcode {
                // MOVS
                0xA4 | 0xA5 => {
                    let v = match w {
                        W::B => self.read8_at(bus, src_seg, self.gpr[SI]) as u32,
                        W::W => self.read16_at(bus, src_seg, self.gpr[SI]) as u32,
                    };
                    match w {
                        W::B => self.write8_at(bus, es, self.gpr[DI], v as u8),
                        W::W => self.write16_at(bus, es, self.gpr[DI], v as u16),
                    }
                    self.gpr[SI] = self.gpr[SI].wrapping_add(delta);
                    self.gpr[DI] = self.gpr[DI].wrapping_add(delta);
                }
                // CMPS
                0xA6 | 0xA7 => {
                    let a = match w {
                        W::B => self.read8_at(bus, src_seg, self.gpr[SI]) as u32,
                        W::W => self.read16_at(bus, src_seg, self.gpr[SI]) as u32,
                    };
                    let b = match w {
                        W::B => self.read8_at(bus, es, self.gpr[DI]) as u32,
                        W::W => self.read16_at(bus, es, self.gpr[DI]) as u32,
                    };
                    alu::sub(a, b, 0, w, &mut self.flags);
                    self.gpr[SI] = self.gpr[SI].wrapping_add(delta);
                    self.gpr[DI] = self.gpr[DI].wrapping_add(delta);
                }
                // STOS
                0xAA | 0xAB => {
                    match w {
                        W::B => self.write8_at(bus, es, self.gpr[DI], self.reg8(0)),
                        W::W => self.write16_at(bus, es, self.gpr[DI], self.gpr[AX]),
                    }
                    self.gpr[DI] = self.gpr[DI].wrapping_add(delta);
                }
                // LODS
                0xAC | 0xAD => {
                    match w {
                        W::B => {
                            let v = self.read8_at(bus, src_seg, self.gpr[SI]);
                            self.set_reg8(0, v);
                        }
                        W::W => {
                            let v = self.read16_at(bus, src_seg, self.gpr[SI]);
                            self.gpr[AX] = v;
                        }
                    }
                    self.gpr[SI] = self.gpr[SI].wrapping_add(delta);
                }
                // SCAS
                _ => {
                    let a = match w {
                        W::B => self.reg8(0) as u32,
                        W::W => self.gpr[AX] as u32,
                    };
                    let b = match w {
                        W::B => self.read8_at(bus, es, self.gpr[DI]) as u32,
                        W::W => self.read16_at(bus, es, self.gpr[DI]) as u32,
                    };
                    alu::sub(a, b, 0, w, &mut self.flags);
                    self.gpr[DI] = self.gpr[DI].wrapping_add(delta);
                }
            }

            match rep {
                None => break,
                Some(kind) => {
                    self.gpr[CX] = self.gpr[CX].wrapping_sub(1);
                    if compares {
                        let zf = has(self.flags, ZF);
                        let keep_going = match kind {
                            Rep::Equal => zf,
                            Rep::NotEqual => !zf,
                        };
                        if !keep_going {
                            break;
                        }
                    }
                }
            }
        }
    }

    // ---- decimal / ASCII adjust -------------------------------------------
    //
    // Faithful to the 8086's published algorithms, including the way each one
    // latches the incoming AF and CF before overwriting them.

    fn daa(&mut self) {
        self.decimal_adjust(false);
    }

    fn das(&mut self) {
        self.decimal_adjust(true);
    }

    /// DAA and DAS, which differ only in the direction of both corrections.
    ///
    /// The published algorithm is subtly wrong about the high correction. It
    /// gives the condition as `old_AL > 99h OR old_CF`, but hardware shifts
    /// that threshold to `9Fh` whenever AF arrives set — so `AL = 9Ah..9Fh`
    /// with AF set is adjusted once, not twice. Carry also turns out to depend
    /// purely on that threshold test, with no contribution from the low
    /// correction's carry-out.
    ///
    /// Derived from, and exact against, all 1024 reachable `(AL, AF, CF)`
    /// inputs in the hardware corpus for both opcodes.
    fn decimal_adjust(&mut self, subtract: bool) {
        let old_al = self.reg8(0);
        let old_cf = has(self.flags, CF);
        let old_af = has(self.flags, AF);
        let mut al = old_al;

        let low_correction = (al & 0x0F) > 9 || old_af;
        if low_correction {
            al = if subtract {
                al.wrapping_sub(6)
            } else {
                al.wrapping_add(6)
            };
        }

        let threshold = if old_af { 0x9F } else { 0x99 };
        let high_correction = old_cf || old_al > threshold;
        if high_correction {
            al = if subtract {
                al.wrapping_sub(0x60)
            } else {
                al.wrapping_add(0x60)
            };
        }

        self.set_reg8(0, al);
        set_flag(&mut self.flags, AF, low_correction);
        set_flag(&mut self.flags, CF, high_correction);
        alu::set_szp(&mut self.flags, al as u32, W::B);
    }

    fn aaa(&mut self) {
        let al = self.reg8(0);
        if (al & 0x0F) > 9 || has(self.flags, AF) {
            self.set_reg8(0, (al.wrapping_add(6)) & 0x0F);
            let ah = self.reg8(4);
            self.set_reg8(4, ah.wrapping_add(1));
            set_flag(&mut self.flags, AF, true);
            set_flag(&mut self.flags, CF, true);
        } else {
            self.set_reg8(0, al & 0x0F);
            set_flag(&mut self.flags, AF, false);
            set_flag(&mut self.flags, CF, false);
        }
    }

    fn aas(&mut self) {
        let al = self.reg8(0);
        if (al & 0x0F) > 9 || has(self.flags, AF) {
            self.set_reg8(0, (al.wrapping_sub(6)) & 0x0F);
            let ah = self.reg8(4);
            self.set_reg8(4, ah.wrapping_sub(1));
            set_flag(&mut self.flags, AF, true);
            set_flag(&mut self.flags, CF, true);
        } else {
            self.set_reg8(0, al & 0x0F);
            set_flag(&mut self.flags, AF, false);
            set_flag(&mut self.flags, CF, false);
        }
    }
}

/// Replay the divide core to recover the flags an IDIV sign-fixup trap leaves.
///
/// This is the one place the interpreter imitates microcode rather than
/// architecture, because the flags in question are not a function of the
/// operands — they are a function of where the loop stopped.
///
/// The 8086 divides by binary long division over `tmpa:tmpc` as a single
/// double-width shift register. Rotating `tmpc` left pushes its top bit into
/// `tmpa`'s bottom while a quotient bit enters at the bottom of `tmpc`, and
/// because a successful subtraction *clears* carry, what accumulates in `tmpc`
/// is the quotient's complement. A final rotate then moves that complement's
/// top bit into carry, and the sign fixup traps when it finds carry clear —
/// which is precisely why a stacked FLAGS word from this path always shows
/// carry clear.
///
/// A rotate writes only carry, so sign, zero, parity, auxiliary carry and
/// overflow all survive from the loop's last comparison. Exact against all
/// 5,233 such vectors in the hardware corpus.
///
/// Structure follows Ken Shirriff's reverse-engineering of the 8086 divide
/// microcode: <https://www.righto.com/2023/04/reverse-engineering-8086-divide-microcode.html>
fn cord_overflow_flags(high: u32, low: u32, divisor: u32, w: W, entry_flags: u16) -> u16 {
    let bits = match w {
        W::B => 8u32,
        W::W => 16,
    };
    let mask = w.mask();
    let top = bits - 1;

    let (mut tmpa, mut tmpc) = (high, low);
    // The pre-check compare borrowed, or we would have trapped there instead.
    let mut carry = 1u32;
    let mut flags = entry_flags;

    for _ in 0..bits {
        let out_c = (tmpc >> top) & 1;
        tmpc = ((tmpc << 1) | carry) & mask;
        let out_a = (tmpa >> top) & 1;
        tmpa = ((tmpa << 1) | out_c) & mask;

        // Every iteration performs the comparison; only its result is
        // conditional. `out_a` means the shift overflowed past the operand
        // width, so the divisor certainly fits.
        let diff = alu::sub(tmpa, divisor, 0, w, &mut flags);
        if out_a == 1 || tmpa >= divisor {
            tmpa = diff;
            carry = 0;
        } else {
            carry = 1;
        }
    }

    // Carry is clear by construction: it is the condition that fired the trap.
    flags & !CF
}
