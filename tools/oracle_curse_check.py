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
    o.w16(BODY+0x8, 0x7777)  # avoid the kind-0 false match on the search
    # the equipment BLOCK (flag-gated +0x2e&4): a slot array whose
    # entries are far item pointers.
    BLOCK = 0x6a000
    o.zero(BLOCK, 0x40)
    o.w16(ACT+0x1c, BLOCK & 0xF); o.w16(ACT+0x1e, BLOCK >> 4)
    ob = o.r16(ACT+0x2e); o.w16(ACT+0x2e, ob | 4)
    o.w16(BLOCK+0, ITEM & 0xF); o.w16(BLOCK+2, ITEM >> 4)
    o.w16(ITEM+0x8, 0x30)
    o.w16(CH+0x12, 10)
    o.w16(0x40570+0x143, ACT & 0xF); o.w16(0x40570+0x145, ACT >> 4)
    o.w16(0x53400, 1); o.w16(0x53402, 0)
    o.zero(FREE, 0x100)
    o.w16(0x513B0+0x1be, FREE & 0xF); o.w16(0x513B0+0x1c0, FREE >> 4)
    try:
        o.call_far(fn, [ACT & 0xF, ACT >> 4, ITEM & 0xF, ITEM >> 4], cs=cs)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints, hex(o.r16(FREE+0x8)), hex(o.r16(ITEM+0x18)), hex(o.r16(ITEM+0x1a))

for name, fn, cs in (("cb32", 0x2436b, 0x21b3), ("cb37", 0x230af, 0x21b3),
                     ("cb44", 0x2c125, 0x2bd6), ("cb48", 0x2e83d, 0x2bd6)):
    print(name, run(fn, cs))
