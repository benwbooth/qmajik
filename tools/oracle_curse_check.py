"""Curse pair with an inventory item (+0x18 chain) present."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACT, BODY, CH, ITEM, FREE = 0x62000, 0x62800, 0x63000, 0x69000, 0x67000
def run(fn, cs):
    o = Oracle()
    prints=[]
    def printer(x):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=x.uc.reg_read(UC_X86_REG_SP); ss=x.uc.reg_read(UC_X86_REG_SS)
        prints.append(x.r16(ss*16+sp+4))
    o.stub_far(0x074e, 0x030b, printer)
    o.stub_far(0x074e, 0x061e, lambda x: prints.append(-1))
    o.stub_far(0x3625, 0x1249, lambda x: None)
    for r in (ACT, BODY, CH, ITEM):
        o.zero(r, 0x100)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    o.w16(ACT+0x1c, ITEM & 0xF); o.w16(ACT+0x1e, ITEM >> 4)
    o.w16(ITEM+0x8, 0x30)
    o.w16(CH+0x12, 10)
    o.w16(0x40570+0x143, ACT & 0xF); o.w16(0x40570+0x145, ACT >> 4)
    o.w16(0x53400, 1); o.w16(0x53402, 0)
    o.zero(FREE, 0x100)
    o.w16(0x513B0+0x1be, FREE & 0xF); o.w16(0x513B0+0x1c0, FREE >> 4)
    try:
        o.call_far(fn, [ACT & 0xF, ACT >> 4, CH & 0xF, CH >> 4], cs=cs)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints, hex(o.r16(FREE+0x8)), hex(o.r16(ITEM+0x18)), hex(o.r16(ITEM+0x1a))

for name, fn, cs in (("curse29", 0x24959, 0x21b3), ("uncurse160", 0x257b5, 0x254c)):
    print(name, run(fn, cs))
