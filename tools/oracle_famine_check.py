"""Execution-verify the famine tick ladder (cb118, 1bbc:0fe7)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; ACT = 0x62000; FAM = 0x63000; BODY = 0x62800

def run(meter, hp=20, roll=50):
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
    def one_to(o):
        from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
        o.uc.reg_write(UC_X86_REG_AX, roll); o.uc.reg_write(UC_X86_REG_DX, 0)
    orc.stub_far(0x074e, 0x0573, one_to)
    FREE = 0x67000
    orc.zero(FREE, 0x200)
    for i in range(4):
        rec = FREE + i*0x40
        nxt = FREE + (i+1)*0x40 if i < 3 else 0
        orc.w16(rec+0, nxt & 0xF if nxt else 0); orc.w16(rec+2, nxt >> 4 if nxt else 0)
    orc.w16(0x513B0+0x1be, FREE & 0xF); orc.w16(0x513B0+0x1c0, FREE >> 4)
    orc.zero(ACT, 0x100); orc.zero(FAM, 0x40); orc.zero(BODY, 0x80)
    orc.w16(ACT+0x14, BODY & 0xF); orc.w16(ACT+0x16, BODY >> 4)
    orc.w16(BODY+0x10, hp)
    # cb118's child = the famine record itself (kind 0x59): the callback
    # gets (child, actor) like the status appliers.
    orc.w16(FAM+0x8, 0x59); orc.w16(FAM+0x12, meter)
    orc.w16(FAM+0xe, 0x3fe)  # the famine child's code word
    # link child->owner? appliers take (child_off, child_seg, actor...)
    orc.w16(G+0x143, ACT & 0xF); orc.w16(G+0x145, ACT >> 4)
    try:
        orc.call_far(0x1CBA7, [ACT & 0xF, ACT >> 4, FAM & 0xF, FAM >> 4], cs=0x1bbc)
    except Exception:
        prints.append("crash")
    return prints, orc.r16(FAM+0x12), orc.r16(BODY+0x10)

for name, meter, roll in [("famished 20 roll1", 20, 1), ("hungry 80 roll1", 80, 1), ("quiet 200 roll1", 200, 1)]:
    prints, m2, hp2 = run(meter, roll=roll)
    head = "?"
    print(f"{name}: meter {m2} hp {hp2} prints={prints}")
