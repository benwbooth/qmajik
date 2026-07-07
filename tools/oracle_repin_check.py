"""Re-run the pinned silences with the body-kind fix (BODY+0x8 nonzero)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACT, BODY, CH = 0x62000, 0x62800, 0x63000
def run(fn, cs, seed=1):
    o = Oracle()
    prints=[]
    def printer(x):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=x.uc.reg_read(UC_X86_REG_SP); ss=x.uc.reg_read(UC_X86_REG_SS)
        prints.append(x.r16(ss*16+sp+4))
    o.stub_far(0x074e, 0x030b, printer)
    o.stub_far(0x074e, 0x061e, lambda x: prints.append(-1))
    o.stub_far(0x3625, 0x1249, lambda x: None)
    o.stub_far(0x0f48, 0x005f, lambda x: None)
    o.zero(ACT, 0x100); o.zero(BODY, 0x80); o.zero(CH, 0x40)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    o.w16(BODY+0x8, 0x7777)
    o.w16(CH+0x10, getattr(run, 'ch10', 0))
    o.w16(BODY+0x10, 30)
    o.w16(CH+0x8, 0x7777); o.w16(CH+0x12, 10)
    o.w16(0x40570+0x143, ACT & 0xF); o.w16(0x40570+0x145, ACT >> 4)
    o.w16(0x40570+0x135, ACT & 0xF); o.w16(0x40570+0x137, ACT >> 4)
    for off, val in ((0x62, 100), (0x64, 13), (0x66, 7), (0x68, 3), (0x6a, 2)):
        o.w16(0x40570+off, val)
    o.w16(0x53400, seed); o.w16(0x53402, 0)
    FREE = 0x67000
    o.zero(FREE, 0x100)
    o.w16(0x513B0+0x1be, FREE & 0xF); o.w16(0x513B0+0x1c0, FREE >> 4)
    try:
        o.call_far(fn, [CH & 0xF, CH >> 4, CH & 0xF, CH >> 4], cs=cs)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints, o.r16(BODY+0x10)

run.ch10 = 0x80
for name, fn, cs in (("cb15", 0x2dbd5, 0x2bd6), ("cb16", 0x2ddad, 0x2bd6),
                     ("cb37", 0x230af, 0x21b3), ("cb44", 0x2c125, 0x2bd6),
                     ("cb48", 0x2e83d, 0x2bd6)):
    for seed in (1, 4):
        prints, hp = run(fn, cs, seed)
        if prints or hp != 30:
            print(f"{name} seed={seed}: hp {hp}, prints={prints}")
            break
    else:
        print(f"{name}: still silent")
