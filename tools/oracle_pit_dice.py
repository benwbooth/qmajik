"""Measure cb75's post-dodge damage at two magnitudes."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACT, BODY, CH = 0x62000, 0x62800, 0x63000
def run(mag, roll):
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
    def rng_stub(x):
        from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
        x.uc.reg_write(UC_X86_REG_AX, roll)
        x.uc.reg_write(UC_X86_REG_DX, 0)
    o.stub_far(0x3eff, 0x001e, rng_stub)   # the raw RNG (mod-100 feed)
    o.stub_far(0x074e, 0x0573, rng_stub)   # one_to
    o.zero(ACT, 0x100); o.zero(BODY, 0x80); o.zero(CH, 0x40)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    o.w16(BODY+0x8, 0x7777); o.w16(BODY+0x10, 100)
    o.w16(CH+0x8, 0x7777); o.w16(CH+0x12, mag)
    o.w16(0x40570+0x143, ACT & 0xF); o.w16(0x40570+0x145, ACT >> 4)
    o.w16(0x40570+0x135, ACT & 0xF); o.w16(0x40570+0x137, ACT >> 4)
    try:
        o.call_far(0x30CA8, [ACT & 0xF, ACT >> 4, CH & 0xF, CH >> 4], cs=0x2f51)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints, 100 - o.r16(BODY+0x10)

for mag, roll in ((10, 99), (10, 5), (20, 99), (30, 99)):
    prints, dmg = run(mag, roll)
    print(f"mag={mag} roll={roll}: dmg {dmg}, prints={prints[:3]}")
