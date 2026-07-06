#!/usr/bin/env python3
"""Differential oracle for the item touch leaves: cb14 poison-weapon
(`0x244A6`) and cb86 mend (`0x31E98`) — the child fields and the mend
arithmetic against the executing original."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_SS, UC_X86_REG_SP

ITEM = 0x62000; TRIG = 0x63000; POOL = 0x66000; ACTOR = 0x64000
SEED_FLAT = 0x53400
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x041d, 0x26de), (0x041d, 0x2a22), (0x0d01, 0x05e5),
]

def port_rand(seed):
    seed = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
    return seed, (seed >> 16) & 0x7FFF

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

def setup(m):
    orc = Oracle(); ctx = Ctx()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    orc.stub_far(0x041d, 0x2521, ctx.record_create)
    orc.stub_far(0x21b3, 0x00f9, ctx.record_create)
    orc.stub_far(0x21b3, 0x01cb, lambda o: None)
    for b in (ITEM, TRIG, ACTOR):
        orc.zero(b, 0x80)
    orc.w16(TRIG + 0x8, 0x20); orc.w16(TRIG + 0x12, m)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(SEED_FLAT, 0x1234); orc.w16(SEED_FLAT + 2, 0)
    return orc, ctx

def main():
    failures = 0
    # cb14 poison weapon: args (item, trigger)? — the created/attached child
    m = 12
    orc, ctx = setup(m)
    orc.call_far(0x244A6, [ITEM & 0xF, ITEM >> 4, TRIG & 0xF, TRIG >> 4], cs=0x21b3)
    flat = [a for c in ctx.creates for a in c]
    # expect a kind-0x4c child with code 0x402 and the magnitude
    ok = 0x4c in flat and 0x402 in flat and m in flat
    print(f"poison-weapon m={m}: creates={ctx.creates[:2]} {'OK' if ok else 'MISMATCH'}")
    if not ok: failures += 1
    # cb86 mend: condition arithmetic — item condition byte offset? watch writes
    m = 20
    orc, ctx = setup(m)
    orc.w8(ITEM + 0xa, 10)   # preset condition to distinguish set vs add
    before = [orc.r8(ITEM + off) for off in range(0x20)]
    orc.call_far(0x31E98, [ITEM & 0xF, ITEM >> 4, TRIG & 0xF, TRIG >> 4], cs=0x2f51)
    after = [orc.r8(ITEM + off) for off in range(0x20)]
    diffs = [(off, b, a) for off, (b, a) in enumerate(zip(before, after)) if b != a]
    print(f"mend m={m}: byte diffs={diffs}")
    # verify the roll count = 1 draw
    end = orc.r16(SEED_FLAT) | (orc.r16(SEED_FLAT + 2) << 16)
    s, raw = port_rand(0x1234)
    roll = raw % (50 - m) + 1
    print(f"  expected single draw one_to({50-m}) = {roll}; stream advanced {'1 draw' if s == end else 'other'}")
    print(f"item leaves: {'OK' if failures == 0 else f'{failures} MISMATCHES'}")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
