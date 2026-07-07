"""Execution-verify cb17 (0x2AA27): the pool step."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACT, BODY, CH = 0x62000, 0x62800, 0x63000
def run(mag):
    o = Oracle()
    prints=[]
    def printer(x):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=x.uc.reg_read(UC_X86_REG_SP); ss=x.uc.reg_read(UC_X86_REG_SS)
        prints.append(x.r16(ss*16+sp+4))
    o.stub_far(0x074e, 0x030b, printer)
    o.stub_far(0x074e, 0x061e, lambda x: prints.append(-1))
    o.stub_far(0x3625, 0x1249, lambda x: None)
    o.zero(ACT, 0x100); o.zero(BODY, 0x80); o.zero(CH, 0x40)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    o.w16(BODY+0x8, 0x7777)
    o.w16(CH+0x8, 0x25); o.w16(CH+0x12, mag)
    o.w16(0x40570+0x143, ACT & 0xF); o.w16(0x40570+0x145, ACT >> 4)
    o.w16(0x40570+0x135, ACT & 0xF); o.w16(0x40570+0x137, ACT >> 4)
    o.w16(0x53400, 1); o.w16(0x53402, 0)
    try:
        o.call_far(0x2AA27, [ACT & 0xF, ACT >> 4, CH & 0xF, CH >> 4], cs=0x2844)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints

for mag in (0, 3, 7):
    print(f"mag={mag}: prints={run(mag)}")
