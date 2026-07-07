"""The death screen's execution: 0x10ecb fires the exact line."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

def run():
    o = Oracle()
    prints=[]
    def printer(x):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=x.uc.reg_read(UC_X86_REG_SP); ss=x.uc.reg_read(UC_X86_REG_SS)
        prints.append(x.r16(ss*16+sp+4))
    o.stub_far(0x074e, 0x030b, printer)
    for seg, off in ((0x074e,0x061e),(0x3625,0x1249),(0x3f4a,0x0043),(0x074e,0x0573)):
        o.stub_far(seg, off, lambda x: None)
    def esc(x):
        from unicorn.x86_const import UC_X86_REG_AX
        x.uc.reg_write(UC_X86_REG_AX, 0x1b)
    o.stub_far(0x041d, 0x3114, esc)
    try:
        o.call_far(0x10ECB, [], cs=0xf48)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints

print("death screen:", run())
