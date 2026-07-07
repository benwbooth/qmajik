import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn import UC_HOOK_MEM_READ

ACT, BODY = 0x62000, 0x62800
orc = Oracle()
for seg, off in [(0x074e,0x030b),(0x074e,0x061e),(0x127b,0x0076),(0x127b,0x1c43),
                 (0x3625,0x1249),(0x1bbc,0x1498),(0x1bbc,0x14ca),(0x041d,0x3223),
                 (0x337f,0x06be),(0x041d,0x3114),(0x0d01,0x05e5)]:
    orc.stub_far(seg, off, lambda o: None)
orc.zero(ACT, 0x100); orc.zero(BODY, 0x80)
orc.w16(ACT+0x14, BODY & 0xF); orc.w16(ACT+0x16, BODY >> 4)
# The shrine: actor at (0,0); tile-cell array via [4057:0x108]
# (cell = base + x*0x190 + y*8, chain head at cell+0), object at CELLS0.
CELLS, SHRINE = 0x64000, 0x64800
orc.zero(CELLS, 0x200); orc.zero(SHRINE, 0x40)
orc.w16(0x40570+0x108, CELLS & 0xF); orc.w16(0x40570+0x10a, CELLS >> 4)
orc.w16(CELLS+0, SHRINE & 0xF); orc.w16(CELLS+2, SHRINE >> 4)
orc.w8(SHRINE+0x13, 1)   # deity index 1
orc.w16(SHRINE+0x12, 1)  # state
orc.w16(SHRINE+0, 0); orc.w16(SHRINE+2, 0)
readers=set()
def hook(uc, access, address, size, value, _):
    if 0x52c1a <= address <= 0x52c2a or 0x52c6a <= address <= 0x52cc0:
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        readers.add(uc.reg_read(UC_X86_REG_CS)*16 + uc.reg_read(UC_X86_REG_IP))
orc.uc.hook_add(UC_HOOK_MEM_READ, hook)
from unicorn import UC_HOOK_CODE
trace=[]
def code_hk(uc, addr, size, _):
    if (0x1D70F <= addr <= 0x1DA80 or 0x6800 <= addr <= 0x6900) and (not trace or trace[-1] != addr):
        trace.append(addr)
orc.uc.hook_add(UC_HOOK_CODE, code_hk)
try:
    orc.call_far(0x1D70F, [ACT & 0xF, ACT >> 4], cs=0x1000, max_insns=3_000_000)
except Exception as e:
    print(f"(run ended: {e})")
print("tier readers:", [hex(r) for r in sorted(readers)][:8] or "none")
print("last 14 pcs:", [hex(a) for a in trace[-14:]])
