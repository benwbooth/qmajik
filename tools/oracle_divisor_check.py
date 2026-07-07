"""Differential: the attack turn-delay divisor (34f9:04ea = 0x3547A)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX

ACT, BODY, CH = 0x62000, 0x62800, 0x63000
def run(power_mag):
    o = Oracle()
    for seg, off in ((0x074e,0x030b),(0x074e,0x061e),(0x3625,0x1249),(0x074e,0x0573)):
        o.stub_far(seg, off, lambda x: None)
    o.zero(ACT, 0x100); o.zero(BODY, 0x80); o.zero(CH, 0x40)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    o.w16(BODY+0x8, 0x7777)
    if power_mag:
        o.w16(ACT+0x8, CH & 0xF); o.w16(ACT+0xa, CH >> 4)
        o.w16(CH+0x8, 0x57); o.w16(CH+0xe, 0x41e); o.w16(CH+0x12, power_mag)
    o.call_far(0x3547A, [ACT & 0xF, ACT >> 4], cs=0x34f9)
    return o.uc.reg_read(UC_X86_REG_AX)

for p in (0, 10, 20, 40):
    print(f"power {p}: divisor = {run(p)}")
