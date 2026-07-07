"""Probe the melee hit resolver (34f9:00dd = 0x3506D)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX

ATK, DEF, BA, BD = 0x62000, 0x62400, 0x62800, 0x62c00
def run(roll, atk_power=10, def_power=5):
    orc = Oracle()
    prints=[]
    orc.stub_far(0x074e, 0x030b, lambda o: prints.append("p"))
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append("c"))
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    def one_to_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX as AXR, UC_X86_REG_DX
        o.uc.reg_write(AXR, roll); o.uc.reg_write(UC_X86_REG_DX, 0)
    orc.stub_far(0x074e, 0x0573, one_to_stub)
    for a, b in ((ATK, BA), (DEF, BD)):
        orc.zero(a, 0x100); orc.zero(b, 0x80)
        orc.w16(a+0x14, b & 0xF); orc.w16(a+0x16, b >> 4)
        orc.w16(b+0x10, 30)
    orc.w8(BA+0x5, atk_power)  # combat power guesses
    orc.w8(BD+0x5, def_power)
    try:
        orc.call_far(0x3506D, [ATK & 0xF, ATK >> 4, DEF & 0xF, DEF >> 4], cs=0x34f9)
        ax = orc.uc.reg_read(UC_X86_REG_AX)
        return ax, orc.r16(BD+0x10), prints
    except Exception as e:
        return f"crash:{type(e).__name__}", orc.r16(BD+0x10), prints

def threshold(atk, dfn):
    lo, hi = 1, 21
    while lo < hi:
        mid = (lo+hi)//2
        r = run(mid, atk, dfn)
        if isinstance(r[0], int) and r[0] == 1:
            lo = mid+1
        else:
            hi = mid
    return lo  # first missing roll = threshold
for atk, dfn in ((0,0),(10,0),(0,10),(10,10),(20,0)):
    print(f"atk={atk} def={dfn}: threshold {threshold(atk,dfn)}")
