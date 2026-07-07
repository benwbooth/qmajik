"""Execution-verify the yell gates (0x26176): confusion + silence."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; ACT = 0x62000; CH = 0x63000

def run(confused, silent):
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
    orc.stub_far(0x041d, 0x3114, lambda o: None)
    def chooser(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0)  # cancel the pick
    orc.stub_far(0x1bbc, 0x048e, chooser)
    orc.zero(ACT, 0x100); orc.zero(CH, 0x40)
    if confused:
        # the kind-0x89 confusion child on the actor
        orc.w16(ACT+0x8, CH & 0xF); orc.w16(ACT+0xa, CH >> 4)
        orc.w16(CH+0x8, 0x89)
    CELLS, FIELD = 0x64000, 0x64800
    orc.zero(CELLS, 0x800); orc.zero(FIELD, 0x40)
    orc.w16(G+0x108, CELLS & 0xF); orc.w16(G+0x10a, CELLS >> 4)
    if silent:
        # a kind-0x98 silence object on the yeller's tile (0,0)
        orc.w16(CELLS+0, FIELD & 0xF); orc.w16(CELLS+2, FIELD >> 4)
        orc.w16(FIELD+0x8, 0x98)
    orc.w16(G+0x143, 0x1111); orc.w16(G+0x145, 0x1111)
    try:
        orc.call_far(0x26176, [ACT & 0xF, ACT >> 4], cs=0x254c)
    except Exception:
        prints.append("crash")
    return prints

for name, c, s in [("clean",0,0),("confused",1,0),("silenced",0,1)]:
    print(f"{name}: prints={run(c,s)}")
