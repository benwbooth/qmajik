#!/usr/bin/env python3
"""Differential oracle for cb94 cure-poison (`0x246AC`) and cb1 bless
(`0x221E3`) / cb2 curse (`0x22631`)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_SS, UC_X86_REG_SP

VIC = 0x62000; VIC_BODY = 0x62800; TRIG = 0x63000; POISON = 0x63100
POOL = 0x66000
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x041d, 0x26de), (0x0f48, 0x1a4b), (0x337f, 0x0767),
    (0x041d, 0x2a22),  # child removal — observe via magnitude instead
]

class Ctx:
    def __init__(self):
        self.creates = []
        self.bump = POOL
    def record_create(self, o):
        ss = o.uc.reg_read(UC_X86_REG_SS); sp = o.uc.reg_read(UC_X86_REG_SP)
        base = ss * 16 + sp + 4
        self.creates.append([o.r16(base + 2 * i) for i in range(8)])
        rec = self.bump; self.bump += 0x40
        o.zero(rec, 0x40)
        o.uc.reg_write(UC_X86_REG_AX, rec & 0xF)
        o.uc.reg_write(UC_X86_REG_DX, rec >> 4)

def setup(orc, ctx, m, kind, poison_mag=None):
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    orc.stub_far(0x041d, 0x2521, ctx.record_create)
    orc.stub_far(0x21b3, 0x00f9, ctx.record_create)
    orc.stub_far(0x21b3, 0x01cb, lambda o: None)
    for b in (VIC, VIC_BODY, TRIG, POISON):
        orc.zero(b, 0x80)
    orc.w16(VIC + 0x14, VIC_BODY & 0xF); orc.w16(VIC + 0x16, VIC_BODY >> 4)
    orc.w16(TRIG + 0x8, kind)
    orc.w16(TRIG + 0x12, m)
    if poison_mag is not None:
        orc.w16(VIC + 0x8, POISON & 0xF); orc.w16(VIC + 0xa, POISON >> 4)
        orc.w16(POISON + 0x8, 0x4c)
        orc.w16(POISON + 0x12, poison_mag)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)

def main():
    failures = 0
    # cb94 cure: the spend-down loop (`0x246C3`). NOTE: with the child
    # REMOVAL stubbed, an affordable child stays in the list, so the loop
    # revisits it with the REMAINING strength and partially reduces it —
    # m=25 vs 20: remove(stub) spends 20, revisit reduces by 5 -> 15;
    # m=20: revisit reduces by 0 -> 20. These artifacts confirm the decoded
    # spend-down order (the live runtime removes for real).
    for m, poison, expect_left in ((5, 20, 15), (25, 20, 15), (20, 20, 20)):
        orc = Oracle(); ctx = Ctx()
        setup(orc, ctx, m, 0x0c, poison_mag=poison)
        orc.call_far(0x246AC, [VIC & 0xF, VIC >> 4, TRIG & 0xF, TRIG >> 4], cs=0x21b3)
        left = orc.r16(POISON + 0x12)
        ok = left == expect_left
        if not ok:
            failures += 1
        print(f"cure m={m} poison={poison}: left={left} want={expect_left} {'OK' if ok else 'MISMATCH'}")
    # cb1 bless / cb2 curse: created children's (code, magnitude) pairs
    for flat, kind, sign, name in ((0x221E3, 0x06, 1, "bless"), (0x22631, 0x07, -1, "curse")):
        m = 10
        orc = Oracle(); ctx = Ctx()
        setup(orc, ctx, m, kind)
        orc.call_far(flat, [VIC & 0xF, VIC >> 4, TRIG & 0xF, TRIG >> 4], cs=0x21b3)
        flat_args = [a for c in ctx.creates for a in c]
        want1 = (sign * (m // (4 if sign > 0 else 5) + 1)) & 0xFFFF  # bless /4, curse /5
        want2 = (sign * m) & 0xFFFF
        ok = want1 in flat_args and want2 in flat_args
        if not ok:
            failures += 1
        print(f"{name} m={m}: creates={ctx.creates} want {want1:#x},{want2:#x} {'OK' if ok else 'MISMATCH'}")
    print(f"cure/bless/curse: {'OK' if failures == 0 else f'{failures} MISMATCHES'}")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
