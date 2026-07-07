"""Directly verify the effect scorer (2bd6:2296 = 0x2DFF6)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX

ACT, BODY, CH = 0x62000, 0x62800, 0x63000
def run(code, base, child_kind=None, child_code=None, child_mag=0):
    orc = Oracle()
    orc.stub_far(0x074e, 0x030b, lambda o: None)
    orc.stub_far(0x074e, 0x061e, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    orc.stub_far(0x074e, 0x0573, lambda o: None)
    orc.zero(ACT, 0x100); orc.zero(BODY, 0x80); orc.zero(CH, 0x40)
    orc.w16(ACT+0x14, BODY & 0xF); orc.w16(ACT+0x16, BODY >> 4)
    orc.w8(BODY+0x9, base)
    if child_kind is not None:
        orc.w16(ACT+0x8, CH & 0xF); orc.w16(ACT+0xa, CH >> 4)
        orc.w16(CH+0x8, child_kind)
        orc.w16(CH+0x10, child_code or 0)
        orc.w16(CH+0x12, child_mag)
    orc.call_far(0x2DFF6, [ACT & 0xF, ACT >> 4, code], cs=0x2bd6)
    return orc.uc.reg_read(UC_X86_REG_AX)

# field sweep: distinct values at every body offset; the returned score
# reveals which offset the code maps to.
def sweep(code):
    orc = None
    import importlib
    from emu_oracle import Oracle as O2
    o = O2()
    o.stub_far(0x074e, 0x030b, lambda x: None)
    o.stub_far(0x074e, 0x061e, lambda x: None)
    o.stub_far(0x3625, 0x1249, lambda x: None)
    o.stub_far(0x074e, 0x0573, lambda x: None)
    o.zero(ACT, 0x100); o.zero(BODY, 0x80)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    for off in range(0x20):
        o.w8(BODY+off, 40+off)
    o.call_far(0x2DFF6, [ACT & 0xF, ACT >> 4, code], cs=0x2bd6)
    from unicorn.x86_const import UC_X86_REG_AX
    ax = o.uc.reg_read(UC_X86_REG_AX)
    return ax, (ax-40 if 40 <= ax < 40+0x20 else None)
# chain-attach variants: the effect child on ACT+0x8 vs BODY+0x8, kind sweep
def chain(code, attach, kind):
    from emu_oracle import Oracle as O2
    o = O2()
    for st in ((0x074e,0x030b),(0x074e,0x061e),(0x3625,0x1249),(0x074e,0x0573)):
        o.stub_far(st[0], st[1], lambda x: None)
    o.zero(ACT, 0x100); o.zero(BODY, 0x80); o.zero(CH, 0x40)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    o.w16(attach+0x8, CH & 0xF); o.w16(attach+0xa, CH >> 4)
    o.w16(CH+0x8, kind); o.w16(CH+0x10, code); o.w16(CH+0x12, 12)
    o.call_far(0x2DFF6, [ACT & 0xF, ACT >> 4, code], cs=0x2bd6)
    from unicorn.x86_const import UC_X86_REG_AX
    return o.uc.reg_read(UC_X86_REG_AX)
for attach, aname in ((ACT, "ACT"), (BODY, "BODY")):
    for kind in (0x57, 0x59, 0x46):
        print(f"attach {aname} kind {kind:#x}: score {chain(0x462, attach, kind)}")
