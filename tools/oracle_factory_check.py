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

print(run(0x55, 250, 0x413))
print(run(0x59, 0x190, 0x3fe))
