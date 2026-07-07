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
    FREE = 0x67000
    orc.zero(FREE, 0x200)
    for i in range(4):
        rec = FREE + i*0x40
        nxt = FREE + (i+1)*0x40 if i < 3 else 0
        orc.w16(rec+0, nxt & 0xF if nxt else 0); orc.w16(rec+2, nxt >> 4 if nxt else 0)
    orc.w16(0x513B0+0x1be, FREE & 0xF); orc.w16(0x513B0+0x1c0, FREE >> 4)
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
    # walk the actor's child chain for new kinds
    kinds = []
    off, seg = orc.r16(ACT+0x8), orc.r16(ACT+0xa)
    for _ in range(6):
        if not (off or seg): break
        kinds.append(orc.r16(seg*16+off+0x8))
        off, seg = orc.r16(seg*16+off), orc.r16(seg*16+off+2)
    return prints, orc.r16(FAM+0x12), kinds

for name, meter, nut, roll in [
    ("boundary 600 exact", 0x1F4, 100, 50),
    ("boundary 601", 0x1F5, 100, 50),
    ("choke death (roll 2)", 0x230, 100, 2),
]:
    prints, after, kinds = run(meter, nut, roll)
    print(f"{name}: child-kinds={[hex(k) for k in kinds]} prints={prints}")
