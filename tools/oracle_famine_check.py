"""Execution-verify the famine tick ladder (cb118, 1bbc:0fe7)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; ACT = 0x62000; FAM = 0x63000; BODY = 0x62800

def run(meter, hp=20):
    orc = Oracle()
    prints = []
    def printer(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=o.uc.reg_read(UC_X86_REG_SP); ss=o.uc.reg_read(UC_X86_REG_SS)
        prints.append(o.r16(ss*16+sp+4))
    orc.stub_far(0x074e, 0x030b, printer)
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append(-1))
    orc.stub_far(0x0f48, 0x005f, lambda o: None)
    orc.stub_far(0x3f4a, 0x0043, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    orc.zero(ACT, 0x100); orc.zero(FAM, 0x40); orc.zero(BODY, 0x80)
    orc.w16(ACT+0x14, BODY & 0xF); orc.w16(ACT+0x16, BODY >> 4)
    orc.w16(BODY+0x10, hp)
    # cb118's child = the famine record itself (kind 0x59): the callback
    # gets (child, actor) like the status appliers.
    orc.w16(FAM+0x8, 0x59); orc.w16(FAM+0x12, meter)
    # link child->owner? appliers take (child_off, child_seg, actor...)
    orc.w16(G+0x143, 0x1111); orc.w16(G+0x145, 0x1111)
    try:
        orc.call_far(0x1CBA7, [ACT & 0xF, ACT >> 4, FAM & 0xF, FAM >> 4], cs=0x1bbc)
    except Exception:
        prints.append("crash")
    return prints, orc.r16(FAM+0x12), orc.r16(BODY+0x10)

for name, meter in [("quiet 200", 200), ("hungry 80", 80), ("very hungry 50", 50), ("famished 20", 20), ("starving 5", 5)]:
    prints, m2, hp2 = run(meter)
    print(f"{name}: meter {m2} hp {hp2} prints={prints}")
