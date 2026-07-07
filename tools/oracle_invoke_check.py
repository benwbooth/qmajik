"""Execution-verify the invoke gates (0x1DA83)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; ACT = 0x62000; CH = 0x63000

def run(confused):
    orc = Oracle()
    prints = []
    def printer(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=o.uc.reg_read(UC_X86_REG_SP); ss=o.uc.reg_read(UC_X86_REG_SS)
        prints.append(o.r16(ss*16+sp+4))
    orc.stub_far(0x074e, 0x030b, printer)
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append(-1))
    orc.stub_far(0x127b, 0x0076, lambda o: prints.append("menu"))
    orc.stub_far(0x127b, 0x1c43, lambda o: prints.append("selector"))
    orc.stub_far(0x041d, 0x3114, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    orc.zero(ACT, 0x100); orc.zero(CH, 0x40)
    if confused:
        orc.w16(ACT+0x8, CH & 0xF); orc.w16(ACT+0xa, CH >> 4)
        orc.w16(CH+0x8, 0x89)
    orc.w16(G+0x143, 0x1111); orc.w16(G+0x145, 0x1111)
    try:
        orc.call_far(0x1DA83, [ACT & 0xF, ACT >> 4], cs=0x1000)
    except Exception:
        prints.append("crash")
    return prints

print("clean:", run(0))
print("confused:", run(1))
