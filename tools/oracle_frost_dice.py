"""Isolate the frost's rider die: fixed rolls x two magnitudes."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACT, BODY, CH = 0x62000, 0x62800, 0x63000
def run(mag, roll):
    o = Oracle()
    o.stub_far(0x074e, 0x030b, lambda x: None)
    o.stub_far(0x074e, 0x061e, lambda x: None)
    o.stub_far(0x3625, 0x1249, lambda x: None)
    def one_to_stub(x):
        from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
        x.uc.reg_write(UC_X86_REG_AX, roll)
        x.uc.reg_write(UC_X86_REG_DX, 0)
    o.stub_far(0x074e, 0x0573, one_to_stub)
    o.stub_far(0x3eff, 0x001e, one_to_stub)
    o.zero(ACT, 0x100); o.zero(BODY, 0x80); o.zero(CH, 0x40)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    o.w16(BODY+0x8, 0x7777); o.w16(BODY+0x10, 100)
    o.w16(CH+0x8, 0x7777); o.w16(CH+0x12, mag)
    o.w16(0x40570+0x143, ACT & 0xF); o.w16(0x40570+0x145, ACT >> 4)
    o.call_far(0x2C2F2, [ACT & 0xF, ACT >> 4, CH & 0xF, CH >> 4], cs=0x2bd6)
    return 100 - o.r16(BODY+0x10)

for roll in (1, 2, 5):
    for mag in (10, 30):
        print(f"frost roll={roll} mag={mag}: dmg {run(mag, roll)}")
