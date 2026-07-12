#!/usr/bin/env python3
"""Function-level oracle for MAJIK.EXE.

Loads the game's unpacked load image into a Unicorn 16-bit x86 CPU and executes
individual ORIGINAL functions on the real machine code with controlled arguments
and memory, so a Rust port of a function can be differentially tested against the
byte-exact original behaviour.

The disassembly's flat addresses are offsets into `majik_load.bin`, and every
runtime segment value (DS=0x409f, 0x4057, 0x40ac, 0x5194, ...) resolves as
`flat = seg*16 + off` within that image — so we map the image at address 0 and
flat address == memory address.

Run inside a python env with unicorn:
    nix-shell -p 'python3.withPackages(ps: [ps.unicorn])' --run 'python3 tools/emu_oracle.py'
"""
import os
import struct

from unicorn import (
    Uc,
    UC_ARCH_X86,
    UC_MODE_16,
    UC_HOOK_CODE,
    UC_HOOK_INSN,
    UcError,
)
from unicorn.x86_const import UC_X86_INS_IN, UC_X86_INS_OUT
from unicorn.x86_const import (
    UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX,
    UC_X86_REG_SI, UC_X86_REG_DI, UC_X86_REG_BP, UC_X86_REG_SP,
    UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS,
    UC_X86_REG_IP,
)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMAGE = os.path.join(ROOT, "analysis/disasm/majik/raw/majik_load.bin")

MEM_SIZE = 0x110000            # 1 MiB + a little (real mode + a stop page)
STACK_SEG = 0x9000            # free area above the ~0x53000 image, below video 0xA0000
STACK_TOP = 0xFFF0
RET_CS, RET_IP = 0xF000, 0xFFF0   # far-return marker -> flat 0xFFFF0 (mapped, we stop there)
RET_FLAT = RET_CS * 16 + RET_IP


class Oracle:
    def __init__(self):
        with open(IMAGE, "rb") as f:
            self.image = f.read()
        self.reset()

    def reset(self):
        self.uc = Uc(UC_ARCH_X86, UC_MODE_16)
        cov_path = __import__("os").environ.get("QMAJIK_COVERAGE")
        if cov_path:
            from unicorn import UC_HOOK_BLOCK
            self._coverage = set()
            self.uc.hook_add(UC_HOOK_BLOCK,
                             lambda _uc, addr, _sz, _u: self._coverage.add(addr))
            import atexit

            def _dump(path=cov_path, cov=self._coverage):
                with open(path, "a") as f:
                    for a in sorted(cov):
                        f.write(f"{a:#x}\n")
            atexit.register(_dump)
        self.uc.mem_map(0, MEM_SIZE)
        self.uc.mem_write(0, self.image)
        # A halt-ish sentinel at the far-return address so a stray run there stops.
        self.uc.mem_write(RET_FLAT, b"\xf4")  # hlt
        self._stubs = {}
        self._near_stubs = {}
        self._hook_installed = False

    # -- memory helpers (flat addresses) --
    def r8(self, flat):
        return self.uc.mem_read(flat, 1)[0]

    def r16(self, flat):
        return struct.unpack("<H", self.uc.mem_read(flat, 2))[0]

    def w8(self, flat, v):
        self.uc.mem_write(flat, bytes([v & 0xFF]))

    def w16(self, flat, v):
        self.uc.mem_write(flat, struct.pack("<H", v & 0xFFFF))

    def wbytes(self, flat, data):
        self.uc.mem_write(flat, bytes(data))

    def rbytes(self, flat, n):
        return bytes(self.uc.mem_read(flat, n))

    def zero(self, flat, n):
        self.uc.mem_write(flat, b"\x00" * n)

    # -- stubs: replace an original far function (seg:off) with a python callback --
    def stub_far(self, seg, off, fn):
        """When execution reaches flat seg*16+off, call fn(oracle) which should set
        registers (e.g. AX), then we perform a `retf` (pop ip, cs; sp+=4)."""
        self._stubs[seg * 16 + off] = fn

    def stub_near(self, flat, fn):
        """Near-called routine stub: fn(oracle) then a near RET (pop ip only)."""
        self._near_stubs[flat] = fn

    def _install_hook(self):
        if self._hook_installed:
            return

        def _hook(uc, address, size, _user):
            nfn = self._near_stubs.get(address)
            if nfn is not None:
                nfn(self)
                sp = uc.reg_read(UC_X86_REG_SP)
                ss = uc.reg_read(UC_X86_REG_SS)
                ip = struct.unpack("<H", uc.mem_read(ss * 16 + sp, 2))[0]
                uc.reg_write(UC_X86_REG_SP, (sp + 2) & 0xFFFF)
                uc.reg_write(UC_X86_REG_IP, ip)
                return
            fn = self._stubs.get(address)
            if fn is None:
                return
            fn(self)
            # emulate retf: pop ip, pop cs, discard nothing else (caller cleans args)
            sp = uc.reg_read(UC_X86_REG_SP)
            ss = uc.reg_read(UC_X86_REG_SS)
            ip = struct.unpack("<H", uc.mem_read(ss * 16 + sp, 2))[0]
            cs = struct.unpack("<H", uc.mem_read(ss * 16 + sp + 2, 2))[0]
            uc.reg_write(UC_X86_REG_SP, (sp + 4) & 0xFFFF)
            uc.reg_write(UC_X86_REG_CS, cs)
            uc.reg_write(UC_X86_REG_IP, ip)

        self.uc.hook_add(UC_HOOK_CODE, _hook)
        self._hook_installed = True

    # -- port I/O hooks (IN supplies values, OUT records writes) --
    def hook_io(self, in_values=None, out_log=None):
        """in_values: {port: byte} supplied to IN; out_log: list receiving
        (port, value) for every OUT. Valid until the next reset()."""
        in_values = in_values or {}

        def _in(_uc, port, _size, _user=None):
            return in_values.get(port, 0)

        def _out(_uc, port, _size, value, _user=None):
            if out_log is not None:
                out_log.append((port, value))

        self.uc.hook_add(UC_HOOK_INSN, _in, None, 1, 0, UC_X86_INS_IN)
        self.uc.hook_add(UC_HOOK_INSN, _out, None, 1, 0, UC_X86_INS_OUT)

    # -- run the ORIGINAL instructions from fn entry until a stop PC --
    def call_far_to(self, flat, stop, args=(), max_insns=2_000_000, cs=None):
        """Set up the same far-call frame as call_far but stop when execution
        reaches flat address `stop` (before executing it). Returns True when
        the stop was reached (False = the fn returned/halted first). Read
        registers/memory afterwards for the outputs."""
        uc = self.uc
        self._install_hook()
        sp = STACK_TOP
        ss = STACK_SEG

        def push(v):
            nonlocal sp
            sp = (sp - 2) & 0xFFFF
            uc.mem_write(ss * 16 + sp, struct.pack("<H", v & 0xFFFF))

        for a in reversed(list(args)):
            push(a)
        push(RET_CS)
        push(RET_IP)
        uc.reg_write(UC_X86_REG_SS, ss)
        uc.reg_write(UC_X86_REG_SP, sp)
        uc.reg_write(UC_X86_REG_BP, 0)
        if cs is None:
            cs = (flat >> 4) & 0xFFFF
        ip = flat - cs * 16
        uc.reg_write(UC_X86_REG_CS, cs)
        uc.reg_write(UC_X86_REG_IP, ip)
        try:
            uc.emu_start(flat, stop, count=max_insns)
        except UcError:
            pass
        return self.pc() == stop

    def resume_to(self, stop, max_insns=2_000_000):
        """Continue a call_far_to run from the current PC to another stop."""
        try:
            self.uc.emu_start(self.pc(), stop, count=max_insns)
        except UcError:
            pass
        return self.pc() == stop

    def step(self, n=1):
        """Execute exactly n instructions from the current PC."""
        try:
            self.uc.emu_start(self.pc(), 0x10FFFF, count=n)
        except UcError:
            pass

    def pc(self):
        return (self.uc.reg_read(UC_X86_REG_CS) * 16
                + self.uc.reg_read(UC_X86_REG_IP)) & 0xFFFFF

    def reg(self, const):
        return self.uc.reg_read(const) & 0xFFFF

    # -- call a far (retf) function with C-style word args; returns AX (and DX) --
    def call_far(self, flat, args=(), max_insns=2_000_000, cs=None):
        """cs: real segment base (e.g. from a callback table) so intra-segment
        NEAR calls resolve; defaults to flat>>4 which breaks near calls."""
        uc = self.uc
        self._install_hook()
        sp = STACK_TOP
        ss = STACK_SEG

        def push(v):
            nonlocal sp
            sp = (sp - 2) & 0xFFFF
            uc.mem_write(ss * 16 + sp, struct.pack("<H", v & 0xFFFF))

        for a in reversed(list(args)):
            push(a)
        push(RET_CS)
        push(RET_IP)
        uc.reg_write(UC_X86_REG_SS, ss)
        uc.reg_write(UC_X86_REG_SP, sp)
        uc.reg_write(UC_X86_REG_BP, 0)
        if cs is None:
            cs = (flat >> 4) & 0xFFFF
        ip = flat - cs * 16
        uc.reg_write(UC_X86_REG_CS, cs)
        uc.reg_write(UC_X86_REG_IP, ip)
        uc.emu_start(flat, RET_FLAT, count=max_insns)
        return uc.reg_read(UC_X86_REG_AX), uc.reg_read(UC_X86_REG_DX)


# The runtime tile grid: original code reads far pointer [4057:0x108] and indexes
# tile(x,y) = base + x*0x190 + y*8; word6 is byte +0x6. We point that far pointer
# at a scratch region we control.
GRID_FLAT = 0x60000
GRID_SEG = 0x6000
FARPTR_108 = 0x4057 * 16 + 0x108   # where the grid far pointer lives


def setup_grid(orc):
    orc.zero(GRID_FLAT, 100 * 0x190)      # 100 columns * (50 tiles * 8 bytes)
    orc.w16(FARPTR_108, 0x0000)           # offset
    orc.w16(FARPTR_108 + 2, GRID_SEG)     # segment  -> es:bx = 6000:0000


def set_word6(orc, x, y, v):
    orc.w16(GRID_FLAT + x * 0x190 + y * 8 + 6, v)


def validate_walk_step_blocked(orc):
    """0af5:1663 (flat 0xc5b3): walk collision check (x, y, dir, code) -> 1 blocked
    / 0 clear. Mirror the Rust `walk_step_blocked` scenarios and confirm the
    ORIGINAL agrees."""
    print("[validate] walk_step_blocked (0af5:1663 @ 0xc5b3):")
    cases = []

    # empty grid, vertical up (dir 8), carve code 2 -> clear (0)
    orc.reset(); setup_grid(orc)
    ax, _ = orc.call_far(0xc5b3, [50, 25, 8, 2])
    cases.append(("empty, dir8 -> clear", ax, 0))

    # carve code 2 placed two cells up (y + 2*dy = 25-2 = 23) -> blocked (1)
    orc.reset(); setup_grid(orc); set_word6(orc, 50, 23, 2)
    ax, _ = orc.call_far(0xc5b3, [50, 25, 8, 2])
    cases.append(("code 2 at (50,23), dir8 -> blocked", ax, 1))

    # hard wall (8) in the dir-6 fan (x+2=52 column) -> blocked (1)
    orc.reset(); setup_grid(orc); set_word6(orc, 52, 26, 8)
    ax, _ = orc.call_far(0xc5b3, [50, 25, 6, 2])
    cases.append(("hardwall at (52,26), dir6 -> blocked", ax, 1))

    # dir 6, empty -> clear
    orc.reset(); setup_grid(orc)
    ax, _ = orc.call_far(0xc5b3, [50, 25, 6, 2])
    cases.append(("empty, dir6 -> clear", ax, 0))

    ok = True
    for name, got, exp in cases:
        good = got == exp
        ok = ok and good
        print(f"  {name}: orig={got} port={exp}  {'OK' if good else 'MISMATCH'}")
    return ok


def verify_word6_glyph_table(orc):
    """Data check: the word6 -> display-glyph table at 40ae:0x40cc, 11-byte stride,
    glyph = byte +0 (per the render RE). Confirm the mapping the port relies on."""
    print("[validate] word6 -> display glyph table (40ae:0x40cc, stride 11):")
    base = 0x40ae * 16 + 0x40cc
    expect = {2: 0xFA, 3: 0xDB, 8: 0xDB}
    ok = True
    for word6, exp in expect.items():
        glyph = orc.r8(base + word6 * 11)
        good = glyph == exp
        ok = ok and good
        kind = {2: "floor(anim)", 3: "wall", 8: "hardwall"}[word6]
        print(f"  word6 {word6} ({kind}) -> glyph 0x{glyph:02x} (expect 0x{exp:02x})  {'OK' if good else 'MISMATCH'}")
    return ok


# -------- self-test: validate the harness on known functions --------
def main():
    orc = Oracle()

    # 1) one_to_inclusive (0x7a53): body does `roll = random(); return roll % limit + 1`
    #    (limit==0 -> return 1). It calls the RNG at 0x3eff:0x1e and a long-modulo at
    #    0x0:0x411d. Stub the RNG to a known raw value and check the port's formula
    #    `raw % limit + 1`.
    RNG_SEG, RNG_OFF = 0x3eff, 0x1e

    def check_one_to(limit, raw):
        orc.reset()
        orc.stub_far(RNG_SEG, RNG_OFF, lambda o: o.uc.reg_write(UC_X86_REG_AX, raw))
        ax, _ = orc.call_far(0x7a53, [limit])
        expected = 1 if limit == 0 else (raw % limit) + 1
        ok = ax == expected
        print(f"  one_to_inclusive(limit={limit}, raw={raw}) -> orig {ax}, port {expected}  {'OK' if ok else 'MISMATCH'}")
        return ok

    print("[harness self-test] one_to_inclusive (0x7a53):")
    passed = all([
        check_one_to(6, 0),
        check_one_to(6, 5),
        check_one_to(6, 17),
        check_one_to(4, 3),
        check_one_to(0, 1234),
        check_one_to(0x60, 99),
    ])

    print()
    walk_ok = validate_walk_step_blocked(orc)
    print()
    glyph_ok = verify_word6_glyph_table(orc)

    print()
    all_ok = passed and walk_ok and glyph_ok
    print("RESULT:", "ALL OK" if all_ok else "MISMATCH — harness or port wrong")


if __name__ == "__main__":
    main()
