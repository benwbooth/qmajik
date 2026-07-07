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
        from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP, UC_X86_REG_SS
        sp=o.uc.reg_read(UC_X86_REG_SP); ss=o.uc.reg_read(UC_X86_REG_SS)
        base=ss*16+sp+4
        ox_off=o.r16(base+4); ox_seg=o.r16(base+6)
        oy_off=o.r16(base+8); oy_seg=o.r16(base+10)
        o.w16(ox_seg*16+ox_off, 1); o.w16(oy_seg*16+oy_off, 0)
        o.uc.reg_write(UC_X86_REG_AX, 1)
    orc.stub_far(0x1bbc, 0x048e, chooser)
    orc.zero(ACT, 0x100); orc.zero(CH, 0x40)
    if confused:
        # the kind-0x89 confusion child on the actor
        orc.w16(ACT+0x8, CH & 0xF); orc.w16(ACT+0xa, CH >> 4)
        orc.w16(CH+0x8, 0x89)
    CELLS, FIELD = 0x64000, 0x64800
    orc.zero(CELLS, 0x800); orc.zero(FIELD, 0x40)
    orc.w16(G+0x108, CELLS & 0xF); orc.w16(G+0x10a, CELLS >> 4)
    if silent == 1:
        # a kind-0x98 silence object on the yeller's tile (0,0)
        orc.w16(CELLS+0, FIELD & 0xF); orc.w16(CELLS+2, FIELD >> 4)
        orc.w16(FIELD+0x8, 0x98)
    elif silent == 2:
        # on the TARGET's tile (1,0)
        cell = 0x64000 + 1*0x190
        orc.w16(cell+0, FIELD & 0xF); orc.w16(cell+2, FIELD >> 4)
        orc.w16(FIELD+0x8, 0x98)
    elif silent == 3:
        # the tile-EFFECT chain: cell+4 = index -> [40ac:0x12] array ->
        # chain head -> the kind-0x98 record (yeller's tile 0,0)
        EPTR = 0x66000
        orc.zero(EPTR, 0x40)
        orc.w16(CELLS+4, 1)
        orc.w16(0x40AC0+0x12, EPTR & 0xF); orc.w16(0x40AC0+0x14, EPTR >> 4)
        orc.w16(EPTR+4, FIELD & 0xF); orc.w16(EPTR+6, FIELD >> 4)
        orc.w16(FIELD+0x8, 0x98)
    # the ally at (1,0): tile cell+2 = index 1 -> [40ac:0xe] entry -> ALLY
    ALLY, APTR = 0x65800, 0x65000
    orc.zero(ALLY, 0x100); orc.zero(APTR, 0x40)
    cell = CELLS + 1*0x190
    orc.w16(cell+2, 1)
    orc.w16(0x40AC0+0xe, APTR & 0xF); orc.w16(0x40AC0+0x10, APTR >> 4)
    orc.w16(APTR+4, ALLY & 0xF); orc.w16(APTR+6, ALLY >> 4)
    orc.w8(ALLY+0x2b, 1); orc.w8(ALLY+0x2c, 0)
    orc.w16(G+0x143, 0x1111); orc.w16(G+0x145, 0x1111)
    try:
        orc.call_far(0x26176, [ACT & 0xF, ACT >> 4], cs=0x254c)
    except Exception:
        prints.append("crash")
    return prints

for name, c, s in [("clean",0,0),("confused",1,0),("silence-effect@yeller",0,3)]:
    print(f"{name}: prints={run(c,s)}")
