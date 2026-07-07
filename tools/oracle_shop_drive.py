"""Drive the SHOP entry (cb76, 0x28d4f) through the live screen."""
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
    orc.w8(ACT+0x26, 0x11)  # townsperson/shopkeeper
    orc.w8(ACT+0x2b, 2); orc.w8(ACT+0x2c, 3)  # positioned
    orc.w16(BODY+0x8, 0x7777)
    GRID=0x80000
    orc.zero(GRID, 100*0x190)
    orc.w16(0x40570+0x108, 0x0000); orc.w16(0x40570+0x10a, GRID >> 4)
    cell = GRID + 2*0x190 + 3*8
    orc.w16(cell+6, 2)
    orc.w16(ACT+0x14, BODY & 0xF); orc.w16(ACT+0x16, BODY >> 4)
    orc.w16(0x40570+0x143, ACT & 0xF); orc.w16(0x40570+0x145, ACT >> 4)
    orc.w16(0x40570+0x135, ACT & 0xF); orc.w16(0x40570+0x137, ACT >> 4)
    try:
        orc.call_far(0x28D4F, [ACT & 0xF, ACT >> 4], cs=0x2844, max_insns=5_000_000)
    except Exception as e:
        prints.append(f"crash:{type(e).__name__}")
    return prints

print("ESC:", run([0x1b]))
