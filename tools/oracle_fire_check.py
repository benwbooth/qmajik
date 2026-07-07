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
    if getattr(run, 'fix_roll', None) is not None:
        def one_to_stub(o):
            from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
            o.uc.reg_write(UC_X86_REG_AX, run.fix_roll)
            o.uc.reg_write(UC_X86_REG_DX, 0)
        orc.stub_far(0x074e, 0x0573, one_to_stub)
    orc.zero(ACT, 0x100); orc.zero(CH, 0x40); orc.zero(BODY, 0x80)
    orc.w16(ACT+0x14, BODY & 0xF); orc.w16(ACT+0x16, BODY >> 4)
    orc.w16(BODY+0x10, 30)  # hp
    orc.w16(CH+0x8, 0x0); orc.w16(CH+0x12, mag)
    # the position-resolving class (like cb53 eat): the child's +0xd/+0xe
    # coords -> tile cell+2 actor index -> the victim.
    orc.w8(CH+0xd, 0); orc.w8(CH+0xe, 0)
    CELLS, APTR = 0x64000, 0x65000
    orc.zero(CELLS, 0x800); orc.zero(APTR, 0x40)
    orc.w16(0x40570+0x108, CELLS & 0xF); orc.w16(0x40570+0x10a, CELLS >> 4)
    orc.w16(CELLS+2, 1)
    orc.w16(0x40AC0+0xe, APTR & 0xF); orc.w16(0x40AC0+0x10, APTR >> 4)
    orc.w16(APTR+4, ACT & 0xF); orc.w16(APTR+6, ACT >> 4)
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

run.fix_roll = None
for name, fn, cs in (("curse29", 0x24959, 0x21b3), ("wolf33", 0x254c9, 0x254c),
                     ("webrip130", 0x31034, 0x2f51), ("webstuck154", 0x30fed, 0x2f51),
                     ("uncurse160", 0x257b5, 0x254c)):
    run.target = fn
    run.cs = cs
    for seed in (1, 4):
        run.seed = seed
        prints, hp = run(10)
        if prints or hp != 30:
            print(f"{name} seed={seed}: dmg {30-hp}, prints={prints}")
            break
    else:
        print(f"{name}: silent")
