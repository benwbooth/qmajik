"""Locate the pool-record creation via a write-hook on the tile-effect chains."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn import UC_HOOK_MEM_WRITE

G = 0x40570
orc = Oracle()
for seg, off in [(0x3625,0x1249),(0x3fde,0x000f),(0x3874,0x000a),
                 (0x074e,0x030b),(0x074e,0x061e),(0x0d01,0x000d),
                 (0x0d01,0x172c),(0x0d01,0x17b6)]:
    orc.stub_far(seg, off, lambda o: None)
orc.stub_near(0x987F, lambda o: None)
GRID=0x80000
orc.zero(GRID, 100*0x190)
orc.w16(G+0x108, 0x0000); orc.w16(G+0x10a, GRID >> 4)
CHAINS=0x7A000
orc.zero(CHAINS, 0x6000)
for i, off in enumerate((0x0a,0x0e,0x12)):
    orc.w16(0x40AC0+off, 0x0000)
    orc.w16(0x40AC0+off+2, (CHAINS+i*0x2000) >> 4)
orc.w16(G+0x120, 75)
orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
writers=set()
EFF=CHAINS+2*0x2000
def hook(uc, access, address, size, value, _):
    if EFF <= address < EFF+0x2000:
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        writers.add(uc.reg_read(UC_X86_REG_CS)*16 + uc.reg_read(UC_X86_REG_IP))
orc.uc.hook_add(UC_HOOK_MEM_WRITE, hook)
from unicorn import UC_HOOK_CODE
callers=set()
def code_hk(uc, addr, size, _):
    if addr == 0xB0EE:
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        import struct as st
        sp=uc.reg_read(UC_X86_REG_SP); ss=uc.reg_read(UC_X86_REG_SS)
        ip,cs=st.unpack('<HH', uc.mem_read(ss*16+sp, 4))
        callers.add(cs*16+ip)
orc.uc.hook_add(UC_HOOK_CODE, code_hk)
orc.call_far(0x9E77, [], cs=0x74e, max_insns=50_000_000)
print("tile-effect chain writers:", [hex(w) for w in sorted(writers)][:10] or "none")
print("registrar callers:", [hex(c) for c in sorted(callers)][:10] or "none")
