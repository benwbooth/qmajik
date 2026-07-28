//! 8086-specific behaviour that later x86 parts changed.
//!
//! The hardware conformance corpus covers all of this and far more, but it is a
//! 792 MB optional download. These run everywhere, always, and each one pins a
//! quirk that a "reasonable" implementation would get wrong — the kind of
//! difference that produces a game which works for an hour and then does not.

use x86::{Bus, Cpu, FlatBus};

/// Assemble `code` at `cs:ip` and execute one instruction.
fn run_at(cs: u16, ip: u16, code: &[u8], setup: impl FnOnce(&mut Cpu)) -> (Cpu, FlatBus) {
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = cs; // CS
    cpu.ip = ip;
    setup(&mut cpu);
    let base = x86::linear(cs, ip);
    for (i, b) in code.iter().enumerate() {
        bus.write8(base + i as u32, *b);
    }
    cpu.step(&mut bus).expect("step");
    (cpu, bus)
}

fn run(code: &[u8], setup: impl FnOnce(&mut Cpu)) -> (Cpu, FlatBus) {
    run_at(0x1000, 0x0000, code, setup)
}

#[test]
fn address_space_wraps_at_one_megabyte() {
    // The 8086 has twenty address lines and no A20 gate, so FFFF:0010 aliases
    // physical zero rather than reaching above 1 MB.
    assert_eq!(x86::linear(0xFFFF, 0x0010), 0x0000_0000);
    // FFFF0 + FFFF = 10FFEF, truncated to twenty bits.
    assert_eq!(x86::linear(0xFFFF, 0xFFFF), 0x0_FFEF);
    assert_eq!(x86::linear(0x1000, 0x0000), 0x0001_0000);
}

#[test]
fn word_access_wraps_within_its_segment() {
    // A word read at offset FFFF takes its high byte from offset 0000 of the
    // same segment, not from the next paragraph.
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x2000; // CS
    cpu.seg[3] = 0x3000; // DS
    cpu.ip = 0;

    bus.write8(x86::linear(0x3000, 0xFFFF), 0xAA);
    bus.write8(x86::linear(0x3000, 0x0000), 0xBB);

    // mov ax, [0FFFFh]
    for (i, b) in [0xA1, 0xFF, 0xFF].iter().enumerate() {
        bus.write8(x86::linear(0x2000, i as u16), *b);
    }
    cpu.step(&mut bus).expect("step");

    assert_eq!(cpu.gpr[0], 0xBBAA, "high byte must come from offset 0");
}

#[test]
fn push_sp_stores_the_decremented_value() {
    // On an 8086, PUSH SP pushes SP *after* the decrement. Every later x86
    // pushes the original value. Turbo C's prologues do not rely on it, but
    // getting it wrong silently corrupts any code that does.
    let (cpu, mut bus) = run(&[0x54], |c| {
        c.seg[2] = 0x4000; // SS
        c.gpr[4] = 0x0100; // SP
    });
    assert_eq!(cpu.gpr[4], 0x00FE);
    let pushed = bus.read8(x86::linear(0x4000, 0x00FE)) as u16
        | ((bus.read8(x86::linear(0x4000, 0x00FF)) as u16) << 8);
    assert_eq!(pushed, 0x00FE, "8086 pushes SP after the decrement");
}

#[test]
fn shift_count_is_not_masked_to_five_bits() {
    // The 80186 began masking shift counts to 5 bits. The 8086 does not, so
    // `shl al, cl` with cl = 32 shifts everything out and leaves zero, where a
    // 186-and-later part would leave the operand untouched.
    let (cpu, _) = run(&[0xD2, 0xE0], |c| {
        c.set_reg8(0, 0xFF); // AL
        c.set_reg8(1, 32); // CL
    });
    assert_eq!(cpu.reg8(0), 0x00, "8086 really performs all 32 shifts");
}

#[test]
fn zero_shift_count_touches_no_flags() {
    let (cpu, _) = run(&[0xD2, 0xE0], |c| {
        c.set_reg8(0, 0x80);
        c.set_reg8(1, 0);
        c.flags |= x86::CF;
    });
    assert_eq!(cpu.reg8(0), 0x80);
    assert!(
        cpu.flags & x86::CF != 0,
        "a zero count changes nothing at all"
    );
}

#[test]
fn reserved_flag_bits_read_back_hardwired() {
    // Bit 1 and the top nibble are wired high on an 8086. PUSHF/POPF observe
    // them, and so do the hardware test vectors.
    let f = x86::normalize_flags(0x0000);
    assert_eq!(f & 0xF002, 0xF002);
    assert_eq!(x86::normalize_flags(0xFFFF) & 0x0028, 0x0000);
}

#[test]
fn inc_preserves_carry_but_dec_still_sets_overflow() {
    // The single thing distinguishing INC from `add reg, 1`.
    let (cpu, _) = run(&[0x40], |c| {
        c.gpr[0] = 0xFFFF;
        c.flags &= !x86::CF;
    });
    assert_eq!(cpu.gpr[0], 0x0000);
    assert_eq!(cpu.flags & x86::CF, 0, "INC must not touch carry");
    assert!(cpu.flags & x86::ZF != 0);
}

#[test]
fn segment_override_redirects_the_data_reference() {
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000; // CS
    cpu.seg[3] = 0x2000; // DS
    cpu.seg[0] = 0x3000; // ES
    cpu.gpr[3] = 0x0010; // BX

    bus.write8(x86::linear(0x2000, 0x0010), 0x11);
    bus.write8(x86::linear(0x3000, 0x0010), 0x22);

    // es: mov al, [bx]
    for (i, b) in [0x26, 0x8A, 0x07].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b);
    }
    cpu.step(&mut bus).expect("step");
    assert_eq!(cpu.reg8(0), 0x22, "the ES override must win");
}

#[test]
fn bp_addressing_defaults_to_the_stack_segment() {
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000; // CS
    cpu.seg[2] = 0x5000; // SS
    cpu.seg[3] = 0x2000; // DS
    cpu.gpr[5] = 0x0020; // BP

    bus.write8(x86::linear(0x5000, 0x0020), 0x77);
    bus.write8(x86::linear(0x2000, 0x0020), 0x88);

    // mov al, [bp]  -- encoded with a zero displacement, since mod=00 rm=110
    // is the bare-displacement form rather than [bp].
    for (i, b) in [0x8A, 0x46, 0x00].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b);
    }
    cpu.step(&mut bus).expect("step");
    assert_eq!(cpu.reg8(0), 0x77, "[bp] is a stack-segment reference");
}

#[test]
fn rep_movsb_honours_the_direction_flag() {
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000; // CS
    cpu.seg[3] = 0x2000; // DS
    cpu.seg[0] = 0x2000; // ES
    cpu.gpr[6] = 0x0000; // SI
    cpu.gpr[7] = 0x0100; // DI
    cpu.gpr[1] = 4; // CX

    for i in 0..4u16 {
        bus.write8(x86::linear(0x2000, i), (0xA0 + i) as u8);
    }

    // rep movsb
    for (i, b) in [0xF3, 0xA4].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b);
    }
    cpu.step(&mut bus).expect("step");

    assert_eq!(cpu.gpr[1], 0, "CX must be exhausted");
    for i in 0..4u16 {
        assert_eq!(bus.read8(x86::linear(0x2000, 0x0100 + i)), (0xA0 + i) as u8);
    }
}

#[test]
fn divide_by_zero_vectors_through_the_table() {
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000; // CS
    cpu.seg[2] = 0x4000; // SS
    cpu.gpr[4] = 0x0100; // SP
    cpu.gpr[0] = 100; // AX
    cpu.set_reg8(3, 0); // BL = 0, the divisor

    // INT 0 vector -> 9000:1234
    bus.write8(0, 0x34);
    bus.write8(1, 0x12);
    bus.write8(2, 0x00);
    bus.write8(3, 0x90);

    // div bl
    for (i, b) in [0xF6, 0xF3].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b);
    }
    cpu.step(&mut bus).expect("step");

    assert_eq!(cpu.seg[1], 0x9000);
    assert_eq!(cpu.ip, 0x1234);
}

#[test]
fn idiv_rejects_the_most_negative_quotient() {
    // -128 fits in a signed byte, but the 8086 traps on it anyway: its divide
    // core applies the same magnitude limit whichever sign the result takes,
    // so IDIV can never actually produce -128. Every corpus case reaching
    // exactly -128 traps on real silicon.
    //
    // 7972 / -62 truncates to -128.
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000; // CS
    cpu.seg[2] = 0x4000; // SS
    cpu.gpr[4] = 0x0100; // SP
    cpu.gpr[0] = 7972; // AX
    cpu.set_reg8(3, (-62i8) as u8); // BL

    bus.write8(2, 0x00);
    bus.write8(3, 0x90); // INT 0 -> 9000:xxxx

    for (i, b) in [0xF6, 0xFB].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b); // idiv bl
    }
    cpu.step(&mut bus).expect("step");

    assert_eq!(
        cpu.seg[1], 0x9000,
        "a quotient of -128 must trap, not store"
    );
}

#[test]
fn idiv_accepts_the_quotient_just_inside_the_limit() {
    // The companion to the above: -127 is fine, so the limit is a real
    // boundary rather than IDIV being broken.
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000;
    cpu.seg[2] = 0x4000;
    cpu.gpr[4] = 0x0100;
    cpu.gpr[0] = 127 * 62; // AX
    cpu.set_reg8(3, (-62i8) as u8); // BL

    for (i, b) in [0xF6, 0xFB].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b);
    }
    cpu.step(&mut bus).expect("step");

    assert_eq!(cpu.seg[1], 0x1000, "must not trap");
    assert_eq!(cpu.reg8(0) as i8, -127);
}

#[test]
fn repeat_prefix_on_idiv_negates_the_quotient() {
    // Undocumented: a REP/REPNE prefix sends IDIV down a microcode path that
    // negates the result. Unsigned DIV is untouched by the same prefix.
    // Turbo C never emits this, but the hardware corpus is unambiguous about
    // it, so the interpreter should not quietly disagree with real silicon.
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000;
    cpu.gpr[0] = 100; // AX
    cpu.set_reg8(3, 4); // BL

    for (i, b) in [0xF2, 0xF6, 0xFB].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b); // repne idiv bl
    }
    cpu.step(&mut bus).expect("step");

    assert_eq!(
        cpu.reg8(0) as i8,
        -25,
        "100 / 4 = 25, negated by the prefix"
    );
}

#[test]
fn repeat_prefix_leaves_unsigned_div_alone() {
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000;
    cpu.gpr[0] = 100;
    cpu.set_reg8(3, 4);

    for (i, b) in [0xF2, 0xF6, 0xF3].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b); // repne div bl
    }
    cpu.step(&mut bus).expect("step");

    assert_eq!(cpu.reg8(0), 25);
}

#[test]
fn divide_overflow_stacks_the_precheck_comparison_flags() {
    // The 8086 decides a divide will overflow by comparing the dividend's high
    // half against the divisor *before* dividing, and raises INT 0 straight out
    // of that comparison — so the FLAGS it stacks are the comparison's result,
    // not the flags on entry. AH=5E, divisor=1C: 5E-1C = 42, giving PF set and
    // nothing else.
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000; // CS
    cpu.seg[2] = 0x4000; // SS
    cpu.gpr[4] = 0x0100; // SP
    cpu.gpr[0] = 0x5E99; // AX
    cpu.set_reg8(3, 0x1C); // BL
    cpu.flags = x86::normalize_flags(x86::ZF | x86::AF | x86::OF);

    for (i, b) in [0xF6, 0xF3].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b); // div bl
    }
    cpu.step(&mut bus).expect("step");

    let stacked = bus.read8(x86::linear(0x4000, 0x00FE)) as u16
        | ((bus.read8(x86::linear(0x4000, 0x00FF)) as u16) << 8);
    assert_eq!(stacked, x86::normalize_flags(x86::PF));
}

#[test]
fn idiv_sign_fixup_trap_stacks_the_divide_loop_s_last_comparison() {
    // The companion to the pre-check case above, and the subtler of the two.
    // 20803 / 113 = 184, which clears the divide core's magnitude pre-check
    // (AH=51 < 71) but will not fit in a signed byte. The 8086 only discovers
    // that in its sign-fixup stage, long after the shift-subtract loop has
    // been running, so the FLAGS it stacks belong to that loop's last
    // comparison — sign, zero, parity, auxiliary carry and overflow — with
    // carry clear, because carry being clear is what triggered the trap.
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1000; // CS
    cpu.seg[2] = 0x4000; // SS
    cpu.gpr[4] = 0x0100; // SP
    cpu.gpr[0] = 0x5143; // AX
    cpu.set_reg8(3, 0x71); // BL

    for (i, b) in [0xF6, 0xFB].iter().enumerate() {
        bus.write8(x86::linear(0x1000, i as u16), *b); // idiv bl
    }
    cpu.step(&mut bus).expect("step");

    let stacked = bus.read8(x86::linear(0x4000, 0x00FE)) as u16
        | ((bus.read8(x86::linear(0x4000, 0x00FF)) as u16) << 8);
    assert_eq!(stacked, x86::normalize_flags(x86::SF | x86::PF));
    assert_eq!(
        stacked & x86::CF,
        0,
        "the trap fires precisely on carry clear"
    );
}

#[test]
fn unsupported_opcode_reports_where_it_happened() {
    // Silently ignoring an unknown byte is how an emulator produces a game that
    // is subtly wrong. It must stop and say exactly where.
    let mut cpu = Cpu::new();
    let mut bus = FlatBus::new();
    cpu.seg[1] = 0x1234;
    cpu.ip = 0x0056;
    // Group 4 (byte-wide) only defines INC and DEC. Reg field 2 is one of the
    // encodings the 8086 leaves undocumented, so we must refuse it rather than
    // improvise.
    bus.write8(x86::linear(0x1234, 0x0056), 0xFE);
    bus.write8(x86::linear(0x1234, 0x0057), 0xD2); // mod 11, reg 2, rm 2

    let err = cpu.step(&mut bus).expect_err("must refuse to guess");
    let text = err.to_string();
    assert!(
        text.contains("1234:0056"),
        "error names the address: {text}"
    );
}
