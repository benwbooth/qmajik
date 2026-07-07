"""Execution-verify cb104 (0x2c1b8): the fire field."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACT, CH, BODY = 0x62000, 0x63000, 0x62800
def run(mag):
    orc = Oracle()
    prints=[]
    def printer(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=o.uc.reg_read(UC_X86_REG_SP); ss=o.uc.reg_read(UC_X86_REG_SS)
        prints.append(o.r16(ss*16+sp+4))
    orc.stub_far(0x074e, 0x030b, printer)
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append(-1))
    orc.stub_far(0x0f48, 0x005f, lambda o: None)
    orc.stub_far(0x3f4a, 0x0043, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    orc.zero(ACT, 0x100); orc.zero(CH, 0x40); orc.zero(BODY, 0x80)
    orc.w16(ACT+0x14, BODY & 0xF); orc.w16(ACT+0x16, BODY >> 4)
    orc.w16(BODY+0x10, 30)  # hp
    orc.w16(CH+0x8, 0x0); orc.w16(CH+0x12, mag)
    orc.w16(0x40570+0x143, ACT & 0xF); orc.w16(0x40570+0x145, ACT >> 4)
    orc.w16(0x53400, getattr(run, 'seed', 0x1234)); orc.w16(0x53402, 0)
    try:
        if hasattr(run, 'desc'):
            dseg, doff = run.desc
            orc.call_far(getattr(run, 'target', 0x2C1B8), [doff, dseg, ACT & 0xF, ACT >> 4, CH & 0xF, CH >> 4], cs=getattr(run,'cs',0x2bd6))
        else:
            orc.call_far(getattr(run, 'target', 0x2C1B8), [ACT & 0xF, ACT >> 4, CH & 0xF, CH >> 4], cs=getattr(run,'cs',0x2bd6))
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints, orc.r16(BODY+0x10)

# descriptor-first class: arg1 = a real descriptor (entry 10 of 0x4CA50,
# seg 0x4ca5 off 10*0x21), then the actor pair.
def run_desc(fn, cs, desc_idx, seed):
    run.target = fn
    run.cs = cs
    run.seed = seed
    run.desc = (0x4ca5, desc_idx * 0x21)
    return run(10)
for name, fn in (("freeze110", 0x1fbb8), ("freeze112", 0x1fb32)):
    for seed in (1, 4):
        prints, hp = run_desc(fn, 0x1de8, 10, seed)
        if prints or hp != 30:
            print(f"{name} seed={seed}: dmg {30-hp}, prints={prints}")
            break
    else:
        print(f"{name}: silent")
