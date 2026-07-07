"""The tile-targeted callback class: (effect, x, y)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

CH = 0x63000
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
    o.zero(CH, 0x40)
    o.w16(CH+0x8, 0x7777); o.w16(CH+0x12, 10)
    GRID=0x80000
    o.zero(GRID, 100*0x190)
    o.w16(0x40570+0x108, 0x0000); o.w16(0x40570+0x10a, GRID >> 4)
    cell = GRID + 2*0x190 + 3*8
    o.w16(cell+6, 2)  # floor
    # the occupant: cell+2 = actor index -> [40ac:0xe] ptr array
    ACT, BODY = 0x62000, 0x62800
    o.zero(ACT, 0x100); o.zero(BODY, 0x80)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    o.w16(BODY+0x8, 0x7777); o.w16(BODY+0x10, 30)
    APTR = 0x65000
    o.zero(APTR, 0x40)
    o.w16(cell+2, 1)
    o.w16(0x40AC0+0xe, APTR & 0xF); o.w16(0x40AC0+0x10, APTR >> 4)
    o.w16(APTR+4, ACT & 0xF); o.w16(APTR+6, ACT >> 4)
    # the OBJECT at the cell (cell+0 -> the [40ac:0xa] object array)
    ITEM = 0x69000
    o.zero(ITEM, 0x40)
    o.w16(ITEM+0x8, 0x30)
    OPTR = 0x65800
    o.zero(OPTR, 0x40)
    o.w16(cell+0, 1)
    o.w16(0x40AC0+0xa, OPTR & 0xF); o.w16(0x40AC0+0xc, OPTR >> 4)
    o.w16(OPTR+4, ITEM & 0xF); o.w16(OPTR+6, ITEM >> 4)
    CHAINS=0x7A000
    o.zero(CHAINS, 0x6000)
    for i, off in enumerate((0x0a,0x0e,0x12)):
        o.w16(0x40AC0+off, ((CHAINS+i*0x2000) & 0xFFFF) & 0xF)
        o.w16(0x40AC0+off+2, (CHAINS+i*0x2000) >> 4)
    FREE = 0x67000
    o.zero(FREE, 0x200)
    for i in range(4):
        rec = FREE + i*0x40
        nxt = FREE + (i+1)*0x40 if i < 3 else 0
        o.w16(rec+0, nxt & 0xF if nxt else 0); o.w16(rec+2, nxt >> 4 if nxt else 0)
    o.w16(0x513B0+0x1be, FREE & 0xF); o.w16(0x513B0+0x1c0, FREE >> 4)
    o.w16(0x53400, 1); o.w16(0x53402, 0)
    try:
        o.call_far(fn, [CH & 0xF, CH >> 4, 2, 3], cs=cs)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints, o.r16(0x62800+0x10), hex(o.r16(FREE+0x8))

for name, fn, cs in (("chill50", 0x2e984, 0x2bd6), ("cb96", 0x2ecc0, 0x2bd6), ("cb56", 0x30769, 0x2f51)):
    prints, word6, created = run(fn, cs)
    print(f"{name}: prints={prints}, occupant hp={word6}, created kind={created}")
