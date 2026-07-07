"""Directly verify the child-record factory (21b3:00f9 = 0x21C29)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX

def run(kind, mag, code):
    orc = Oracle()
    FREE = 0x67000
    orc.zero(FREE, 0x200)
    for i in range(4):
        rec = FREE + i*0x40
        nxt = FREE + (i+1)*0x40 if i < 3 else 0
        orc.w16(rec+0, nxt & 0xF if nxt else 0); orc.w16(rec+2, nxt >> 4 if nxt else 0)
    orc.w16(0x513B0+0x1be, FREE & 0xF); orc.w16(0x513B0+0x1c0, FREE >> 4)
    # args per the chest-lock site: (0, code, mag, 0, kind)
    orc.call_far(0x21C29, [kind, code, mag, 0, 0], cs=0x21b3)
    ax = orc.uc.reg_read(UC_X86_REG_AX); dx = orc.uc.reg_read(UC_X86_REG_DX)
    rec = dx*16+ax
    words = {hex(o): hex(orc.r16(rec+o)) for o in range(0, 0x22, 2)}
    return words

# distinct-arg map: where does each argument land in the record?
def run5(a1, a2, a3, a4, a5):
    orc = Oracle()
    FREE = 0x67000
    orc.zero(FREE, 0x200)
    for i in range(4):
        rec = FREE + i*0x40
        nxt = FREE + (i+1)*0x40 if i < 3 else 0
        orc.w16(rec+0, nxt & 0xF if nxt else 0); orc.w16(rec+2, nxt >> 4 if nxt else 0)
    orc.w16(0x513B0+0x1be, FREE & 0xF); orc.w16(0x513B0+0x1c0, FREE >> 4)
    from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
    orc.call_far(0x21C29, [a1, a2, a3, a4, a5], cs=0x21b3)
    ax = orc.uc.reg_read(UC_X86_REG_AX); dx = orc.uc.reg_read(UC_X86_REG_DX)
    rec = dx*16+ax
    return {hex(o): hex(orc.r16(rec+o)) for o in range(0x6, 0x16, 2)}
print(run5(0x1111, 0x2222, 0x3333, 0x4444, 0x5555))
