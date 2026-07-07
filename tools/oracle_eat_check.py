"""Execution-verify the eat callback (cb53, 1bbc:0c75): overfeed gates."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; ACT = 0x62000; FAM = 0x63000; ITEM = 0x63800

def run(meter, nutrition, roll=50):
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
    orc.zero(ACT, 0x100); orc.zero(FAM, 0x40); orc.zero(ITEM, 0x40)
    # the actor's famine child: kind 0x59
    orc.w16(ACT+0x8, FAM & 0xF); orc.w16(ACT+0xa, FAM >> 4)
    orc.w16(FAM+0x8, 0x59); orc.w16(FAM+0x12, meter)
    # cb53 resolves the EATER via the ITEM's position (+0xd/+0xe) through
    # the tile-cell actor index.
    orc.w8(ITEM+0xd, 0); orc.w8(ITEM+0xe, 0)
    orc.w16(ITEM+0x12, nutrition)
    CELLS, APTR = 0x64000, 0x65000
    orc.zero(CELLS, 0x800); orc.zero(APTR, 0x40)
    orc.w16(G+0x108, CELLS & 0xF); orc.w16(G+0x10a, CELLS >> 4)
    orc.w16(CELLS+2, 1)
    orc.w16(0x40AC0+0xe, APTR & 0xF); orc.w16(0x40AC0+0x10, APTR >> 4)
    orc.w16(APTR+4, ACT & 0xF); orc.w16(APTR+6, ACT >> 4)
    orc.w16(G+0x143, 0x1111); orc.w16(G+0x145, 0x1111)
    try:
        orc.call_far(0x1C835, [ITEM & 0xF, ITEM >> 4], cs=0x1bbc)
    except Exception:
        prints.append("crash")
    return prints, orc.r16(FAM+0x12)

for name, meter, nut in [("normal eat", 0x100, 100), ("overfeed 550", 0x1F4, 100), ("choke 650", 0x230, 100)]:
    prints, after = run(meter, nut)
    print(f"{name}: meter {hex(after)} prints={prints}")
