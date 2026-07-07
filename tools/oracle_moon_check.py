"""Execution-verify the full-moon effect (0x3BE11): gates + writes."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; A1 = 0x62000; PL = 0x62800; CH = 0x63000

def run(depth, family, marker_mag, roll):
    orc = Oracle()
    events = []
    orc.stub_far(0x074e, 0x030b, lambda o: events.append("print"))
    orc.stub_far(0x074e, 0x061e, lambda o: events.append("printc"))
    orc.stub_far(0x0f48, 0x005f, lambda o: events.append("name"))
    orc.stub_far(0x3f4a, 0x0043, lambda o: events.append("fmt"))
    orc.stub_far(0x2f51, 0x41f9, lambda o: events.append("visual"))
    def one_to(o):
        from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
        o.uc.reg_write(UC_X86_REG_AX, roll); o.uc.reg_write(UC_X86_REG_DX, 0)
    orc.stub_far(0x074e, 0x0573, one_to)
    def los(o):
        from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
        o.uc.reg_write(UC_X86_REG_AX, 1); o.uc.reg_write(UC_X86_REG_DX, 0)
    orc.stub_far(0x041d, 0x0ea1, los)
    orc.zero(A1, 0x100); orc.zero(PL, 0x100); orc.zero(CH, 0x40)
    orc.w16(G+0x13f, A1 & 0xF); orc.w16(G+0x141, A1 >> 4)
    orc.w8(A1+0x27, family)
    orc.w16(A1+0x8, CH & 0xF); orc.w16(A1+0xa, CH >> 4)
    orc.w16(CH+0x8, 0x1c); orc.w16(CH+0x12, marker_mag)
    orc.w16(G+0x143, PL & 0xF); orc.w16(G+0x145, PL >> 4)
    orc.w16(G+0x120, depth)
    orc.call_far(0x3BE11, [], cs=0x3ac8)
    return events, orc.r8(A1+0x2e), orc.r16(CH+0x12)

cases = [
    ("depth 9 gate",        (9, 0, 0, 10),  False),
    ("family 0, roll<=depth",(75, 0, 0, 10), True),
    ("family 0, roll>depth", (75, 0, 0, 80), False),
    ("already marked 0x1b",  (75, 0, 0x1b, 10), False),
    ("family 5 (non-lyc)",   (75, 5, 0, 10), False),
    ("family 0xd",           (75, 0xd, 0, 10), True),
]
for name, args, want in cases:
    events, sprite, mag = run(*args)
    buffed = sprite == 0x61
    ok = buffed == want
    print(f"{name}: sprite={sprite:#x} marker={mag:#x} events={len(events)} buffed={buffed} {'OK' if ok else 'MISMATCH'}")
