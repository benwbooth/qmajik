"""The 1de8 class: (positioned child, target object)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

CH, ITEM = 0x63000, 0x69000
def run(fn):
    o = Oracle()
    prints=[]
    def printer(x):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=x.uc.reg_read(UC_X86_REG_SP); ss=x.uc.reg_read(UC_X86_REG_SS)
        prints.append(x.r16(ss*16+sp+4))
    o.stub_far(0x074e, 0x030b, printer)
    o.stub_far(0x074e, 0x061e, lambda x: prints.append(-1))
    o.stub_far(0x3625, 0x1249, lambda x: None)
    o.zero(CH, 0x40); o.zero(ITEM, 0x40)
    o.w16(CH+0x8, 0x7777); o.w16(CH+0x12, 10)
    o.w8(CH+0xd, 2); o.w8(CH+0xe, 3)
    o.w16(ITEM+0x8, 0x30)
    GRID=0x80000
    o.zero(GRID, 100*0x190)
    o.w16(0x40570+0x108, 0x0000); o.w16(0x40570+0x10a, GRID >> 4)
    cell = GRID + 2*0x190 + 3*8
    o.w16(cell+6, 2)  # floor at the child's coords
    # the viewport (041d:1a33 checks visibility): origin 0,0 size 20x20
    o.w16(0x40570+0x114, 0); o.w16(0x40570+0x116, 0)
    o.w16(0x40570+0xe, 20); o.w16(0x40570+0x10, 20)
    o.w16(0x53400, 1); o.w16(0x53402, 0)
    FREE = 0x67000
    o.zero(FREE, 0x200)
    o.w16(0x513B0+0x1be, FREE & 0xF); o.w16(0x513B0+0x1c0, FREE >> 4)
    try:
        o.call_far(fn, [CH & 0xF, CH >> 4, ITEM & 0xF, ITEM >> 4], cs=0x1de8)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints, hex(o.r16(ITEM+0xc))

for name, fn in (("freeze110", 0x1fbb8), ("freeze112", 0x1fb32), ("cb105", 0x1e0e4),
                 ("cb106", 0x20cee), ("cb107", 0x20fef)):
    prints, mark = run(fn)
    print(f"{name}: prints={prints}, item +0xc={mark}")
