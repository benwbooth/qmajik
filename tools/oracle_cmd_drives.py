"""Drive bash/kick/jump clean scenes."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn import UC_HOOK_INTR
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_EFLAGS

ACT, BODY = 0x62000, 0x62800
def run(feed):
    orc = Oracle()
    prints=[]
    def printer(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=o.uc.reg_read(UC_X86_REG_SP); ss=o.uc.reg_read(UC_X86_REG_SS)
        prints.append(o.r16(ss*16+sp+4))
    orc.stub_far(0x074e, 0x030b, printer)
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append(-1))
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    orc.stub_far(0x127b, 0x0076, lambda o: prints.append("menu"))
    orc.stub_far(0x127b, 0x1c43, lambda o: None)
    keys=list(feed)
    def key_reader(o):
        o.uc.reg_write(UC_X86_REG_AX, keys.pop(0) if keys else 0x1b)
    orc.stub_far(0x041d, 0x3114, key_reader)
    img=open("analysis/disasm/majik/raw/majik_load.bin","rb").read()
    pat=bytes([0x55,0x8b,0xec,0x1e,0x2e,0x8e,0x1e,0xc2,0x01])
    j=0
    while True:
        i=img.find(pat, j, 0x8000)
        if i<0: break
        orc.stub_far(0x0000, i, lambda o: None)
        j=i+1
    def intr_hk(uc, intno, _):
        fl=uc.reg_read(UC_X86_REG_EFLAGS)
        uc.reg_write(UC_X86_REG_EFLAGS, fl & ~1)
        uc.reg_write(UC_X86_REG_AX, 0)
    orc.uc.hook_add(UC_HOOK_INTR, intr_hk)
    orc.zero(ACT, 0x100); orc.zero(BODY, 0x80)
    orc.w16(ACT+0x14, BODY & 0xF); orc.w16(ACT+0x16, BODY >> 4)
    orc.w16(0x40570+0x143, 0x1111); orc.w16(0x40570+0x145, 0x1111)
    try:
        orc.call_far(run.target, [ACT & 0xF, ACT >> 4], cs=getattr(run,'cs',0x1721), max_insns=5_000_000)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints

# gates: clean vs flying (status 0x10) vs confused (kind-0x89 child)
def run2(flying=False, confused=False):
    import types
    return run([0x1b])
import sys
batch2 = (("cast", 0x1721, 0x158), ("status", 0x3874, 0x14ff),
          ("examine", 0x1721, 0x2294), ("eat", 0x1721, 0x15a7),
          ("get", 0x3874, 0x1b30), ("inventory", 0x127b, 0x3524))
for name, cs, off in batch2:
    run.target = cs*16+off
    run.cs = cs
    print(f"{name}: {run([0x1b])}")
