"""Directly verify the find-child walker (041d:2648 = 0x6818)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX

def run(search_kind):
    orc = Oracle()
    A, B, C = 0x63000, 0x63100, 0x63200
    for rec, kind, nxt in ((A, 0x11, B), (B, 0x22, C), (C, 0x33, 0)):
        orc.zero(rec, 0x40)
        orc.w16(rec+0x8, kind)
        orc.w16(rec+0, nxt & 0xF if nxt else 0)
        orc.w16(rec+2, nxt >> 4 if nxt else 0)
    orc.call_far(0x6818, [A & 0xF, A >> 4, search_kind], cs=0x041d)
    ax = orc.uc.reg_read(UC_X86_REG_AX); dx = orc.uc.reg_read(UC_X86_REG_DX)
    return hex(dx*16+ax) if (ax or dx) else "null"

for k in (0x11, 0x22, 0x33, 0x44):
    print(f"find kind {k:#x}: {run(k)}")
