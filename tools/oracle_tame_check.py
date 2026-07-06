#!/usr/bin/env python3
"""Differential oracle for cb52 tame (`0x25826`): gates + success effects —
master pointer (+0xc/+0xe) <- the player global, target cleared, standoff
input clamped to 10, follow/standoff children created."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_SS, UC_X86_REG_SP

VIC = 0x62000; VIC_BODY = 0x62800; TRIG = 0x63000; POOL = 0x66000
PLAYER = 0x64000
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x041d, 0x26de), (0x3874, 0x0532),  # read-line no-op
]

class Ctx:
    def __init__(self, atoi_value):
        self.creates = []
        self.bump = POOL
        self.atoi_value = atoi_value
    def record_create(self, o):
        ss = o.uc.reg_read(UC_X86_REG_SS); sp = o.uc.reg_read(UC_X86_REG_SP)
        base = ss * 16 + sp + 4
        self.creates.append([o.r16(base + 2 * i) for i in range(8)])
        rec = self.bump; self.bump += 0x40
        o.zero(rec, 0x40)
        o.uc.reg_write(UC_X86_REG_AX, rec & 0xF)
        o.uc.reg_write(UC_X86_REG_DX, rec >> 4)
    def atoi(self, o):
        o.uc.reg_write(UC_X86_REG_AX, self.atoi_value)

def run(atoi_value, status_flags=0, master=0):
    orc = Oracle(); ctx = Ctx(atoi_value)
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    orc.stub_far(0x3eb9, 0x000d, ctx.atoi)
    orc.stub_far(0x041d, 0x2521, ctx.record_create)
    orc.stub_far(0x21b3, 0x00f9, ctx.record_create)
    orc.stub_far(0x21b3, 0x01cb, lambda o: None)
    for b in (VIC, VIC_BODY, TRIG, PLAYER):
        orc.zero(b, 0x80)
    orc.w16(VIC + 0x14, VIC_BODY & 0xF); orc.w16(VIC + 0x16, VIC_BODY >> 4)
    orc.w8(VIC + 0x30, status_flags)
    if master:
        orc.w16(VIC + 0xc, master & 0xF); orc.w16(VIC + 0xe, master >> 4)
    orc.w16(VIC + 0x10, 0x7777); orc.w16(VIC + 0x12, 0x7777)  # active target sentinel
    orc.w16(TRIG + 0x8, 0x0e); orc.w16(TRIG + 0x12, 5)
    # player/current-actor globals [0x135/0x137] and [0x143/0x145]
    orc.w16(0x40570 + 0x135, PLAYER & 0xF); orc.w16(0x40570 + 0x137, PLAYER >> 4)
    orc.w16(0x40570 + 0x143, PLAYER & 0xF); orc.w16(0x40570 + 0x145, PLAYER >> 4)
    orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
    orc.call_far(0x25826, [VIC & 0xF, VIC >> 4, TRIG & 0xF, TRIG >> 4], cs=0x254c)
    master_now = orc.r16(VIC + 0xc) | (orc.r16(VIC + 0xe) << 16)
    target_now = orc.r16(VIC + 0x10) | (orc.r16(VIC + 0x12) << 16)
    return master_now, target_now, ctx.creates

def main():
    failures = 0
    # success: standoff 5
    master, target, creates = run(5)
    ok = master == ((PLAYER >> 4) << 16 | (PLAYER & 0xF)) and target == 0
    mags = [c for cr in creates for c in cr]
    ok = ok and 5 in mags
    if not ok: failures += 1
    print(f"tame standoff=5: master={'set' if master else 'unset'} target={'cleared' if target == 0 else 'kept'} creates={creates[:3]} {'OK' if ok else 'MISMATCH'}")
    # clamp: input 25 -> 10
    _, _, creates = run(25)
    mags = [c for cr in creates for c in cr]
    ok = 10 in mags and 25 not in mags
    if not ok: failures += 1
    print(f"tame standoff=25 clamps to 10: creates={creates[:3]} {'OK' if ok else 'MISMATCH'}")
    # no-effect gate: status bit 2
    master, target, creates = run(5, status_flags=2)
    ok = master == 0 and not creates
    if not ok: failures += 1
    print(f"tame immune (status&2): {'no effect OK' if ok else 'MISMATCH'}")
    print(f"cb52 tame (0x25826): {'OK' if failures == 0 else f'{failures} MISMATCHES'}")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
