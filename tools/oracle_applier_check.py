#!/usr/bin/env python3
"""Differential oracle for the cb36 status applier's magnitude transforms
(`0x2FC35`): descriptor flag 0x40 -> magnitude/10+1, 0x80 -> negated,
0x20 -> x4 — checked by executing the ORIGINAL applier on synthesized
records with REAL descriptors (strong 0x6a, weak 0x71, infra-sensitive 0x4c)
and a stubbed bump allocator, then reading the created child's +0x12.
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX

VICTIM = 0x62000
TRIGGER = 0x62100
POOL = 0x66000   # bump-allocated records

class Ctx:
    def __init__(self, orc):
        self.orc = orc
        self.bump = POOL
        self.allocated = []
        self.create_calls = []
    def alloc(self, o):
        rec = self.bump
        self.bump += 0x40
        self.allocated.append(rec)
        o.zero(rec, 0x40)
        o.uc.reg_write(UC_X86_REG_AX, rec & 0xF)
        o.uc.reg_write(UC_X86_REG_DX, rec >> 4)
    def record_create(self, o):
        # 041d:2521 stub: capture stack args, return a pool record.
        from unicorn.x86_const import UC_X86_REG_SS, UC_X86_REG_SP
        ss = o.uc.reg_read(UC_X86_REG_SS); sp = o.uc.reg_read(UC_X86_REG_SP)
        base = ss * 16 + sp + 4  # skip retf ip:cs
        args = [o.r16(base + 2 * i) for i in range(8)]
        self.create_calls.append(args)
        self.alloc(o)

STUB_NOOP = [
    (0x1bbc, 0x1498), (0x1bbc, 0x14ca),      # string copy/append
    (0x074e, 0x030b), (0x074e, 0x061e),      # prints
    (0x3fde, 0x000f),                         # timer
    (0x041d, 0x26de),                         # scheduled-event insert
    (0x3874, 0x000a),                         # refresh
    (0x3625, 0x1249),                         # sound
]

def run_case(desc_index, magnitude):
    orc = Oracle()
    ctx = Ctx(orc)
    for seg, off in STUB_NOOP:
        orc.stub_far(seg, off, lambda o: None)
    # record allocator 21b3:f9 -> bump pool
    orc.stub_far(0x21b3, 0x00f9, ctx.alloc)
    # record link helper 21b3:1cb -> no-op
    orc.stub_far(0x21b3, 0x01cb, lambda o: None)
    # child creator 041d:2521 -> record args + return pool record
    orc.stub_far(0x041d, 0x2521, ctx.record_create)
    orc.zero(VICTIM, 0x40); orc.zero(TRIGGER, 0x40)
    orc.zero(POOL, 0x1000)
    # victim: active, empty effect list
    # trigger child: kind = descriptor index, magnitude at +0x12
    orc.w16(TRIGGER + 0x8, desc_index)
    orc.w16(TRIGGER + 0x12, magnitude)
    # current-actor globals -> someone else (skip message paths)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(0x40570 + 0x13f, 0); orc.w16(0x40570 + 0x141, 0)
    try:
        orc.call_far(0x2FC35, [VICTIM & 0xF, VICTIM >> 4, TRIGGER & 0xF, TRIGGER >> 4])
    except Exception as exc:
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        cs = orc.uc.reg_read(UC_X86_REG_CS); ip = orc.uc.reg_read(UC_X86_REG_IP)
        print(f"  desc {desc_index:#x}: exception at {cs:#x}:{ip:#x} flat {cs*16+ip:#x}")
        raise
    return ctx.create_calls

def main():
    failures = 0
    cases = [
        (0x6a, 25, 25 // 10 + 1),                 # strong: /10+1 -> 3
        (0x71, 25, (-(25 // 10 + 1)) & 0xFFFF),   # weak: negated -> 0xFFFD
        (0x4c, 5, 5 * 4),                          # infra-sensitive: x4 -> 20
    ]
    for desc, mag, expect in cases:
        calls = run_case(desc, mag)
        flat = [a for c in calls for a in c]
        if expect not in flat:
            print(f"APPLIER MISMATCH desc={desc:#x} in={mag}: create args={calls} expected {expect}")
            failures += 1
    print(f"cb36 magnitude transforms (0x2FC35): {'OK' if failures == 0 else 'MISMATCHES'} (3 descriptors)")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
