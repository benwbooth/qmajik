#!/usr/bin/env python3
"""Differential oracle for cb5 command spells (`0x22BA3`): the resist gate —
victim magic-skill effect score (code 0x41b) > 13 ignores the command; at or
below 13 the kind-0x414 command child attaches. Boundary-checked at scores
0 (floored 3), 11, 13, 14, 20."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_SS, UC_X86_REG_SP

VIC = 0x62000; VIC_BODY = 0x62800
TRIG = 0x63000; SKILL = 0x63100
POOL = 0x66000
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x041d, 0x26de),
]

class Ctx:
    def __init__(self):
        self.creates = []
    def record_create(self, o):
        ss = o.uc.reg_read(UC_X86_REG_SS); sp = o.uc.reg_read(UC_X86_REG_SP)
        base = ss * 16 + sp + 4
        self.creates.append([o.r16(base + 2 * i) for i in range(8)])
        o.zero(POOL, 0x40)
        o.uc.reg_write(UC_X86_REG_AX, POOL & 0xF)
        o.uc.reg_write(UC_X86_REG_DX, POOL >> 4)

def run(skill_magnitude):
    orc = Oracle()
    ctx = Ctx()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    orc.stub_far(0x041d, 0x2521, ctx.record_create)
    orc.stub_far(0x21b3, 0x00f9, ctx.record_create)
    orc.stub_far(0x21b3, 0x01cb, lambda o: None)
    for b in (VIC, VIC_BODY, TRIG, SKILL):
        orc.zero(b, 0x80)
    orc.w16(VIC + 0x14, VIC_BODY & 0xF); orc.w16(VIC + 0x16, VIC_BODY >> 4)
    # trigger child: kind = command child 0x8008 (DIE), magnitude 5
    orc.w16(TRIG + 0x8, 0x8008)
    orc.w16(TRIG + 0x12, 5)
    if skill_magnitude is not None:
        # victim's magic-skill child: code 0x41b at +0xe, magnitude at +0x12
        orc.w16(VIC + 0x8, SKILL & 0xF); orc.w16(VIC + 0xa, SKILL >> 4)
        orc.w16(SKILL + 0xe, 0x41b)
        orc.w16(SKILL + 0x12, skill_magnitude)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(0x40570 + 0x13f, 0); orc.w16(0x40570 + 0x141, 0)
    orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
    orc.call_far(0x22BA3, [VIC & 0xF, VIC >> 4, TRIG & 0xF, TRIG >> 4], cs=0x21b3)
    return len(ctx.creates) > 0

def main():
    failures = 0
    cases = [(None, True), (11, True), (13, True), (14, False), (20, False)]
    for skill, expect_obey in cases:
        obeyed = run(skill)
        ok = obeyed == expect_obey
        if not ok:
            failures += 1
        label = "none(floor 3)" if skill is None else str(skill)
        print(f"skill={label}: original {'obeys' if obeyed else 'ignores'} "
              f"port {'obeys' if expect_obey else 'ignores'} {'OK' if ok else 'MISMATCH'}")
    print(f"cb5 command resist gate (0x22BA3): {'OK' if failures == 0 else f'{failures} MISMATCHES'}")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
