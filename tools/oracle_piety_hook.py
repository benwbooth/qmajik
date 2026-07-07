import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn import UC_HOOK_MEM_READ

ACT, BODY = 0x62000, 0x62800
orc = Oracle()
for seg, off in [(0x074e,0x030b),(0x074e,0x061e),(0x127b,0x0076),(0x127b,0x1c43),
                 (0x3625,0x1249),(0x1bbc,0x1498),(0x1bbc,0x14ca),(0x041d,0x3223),
                 (0x337f,0x06be),(0x041d,0x3114),(0x0d01,0x05e5),
                 (0x3f4a,0x0043),(0x3625,0x1d21),(0x3625,0x0f4d),(0x3625,0x0d4c)]:
    orc.stub_far(seg, off, lambda o: None)
# Sidestep the RTL mul quirk: stub one_to to return a fixed roll.
def one_to_stub(o):
    from unicorn.x86_const import UC_X86_REG_AX
    o.uc.reg_write(UC_X86_REG_AX, 1)
orc.stub_far(0x074e, 0x0573, one_to_stub)
orc.zero(ACT, 0x100); orc.zero(BODY, 0x80)
orc.w16(ACT+0x14, BODY & 0xF); orc.w16(ACT+0x16, BODY >> 4)
orc.w8(ACT+0x2f, 1)  # alignment matches the shrine's deity 1
# The shrine linkage (parley-harness pattern): tile cell+0 = the OBJECT
# chain head (the shrine), cell+2 = the actor index into [40ac:0xe].
CELLS, SHRINE, APTR = 0x64000, 0x64800, 0x65000
orc.zero(CELLS, 0x800); orc.zero(SHRINE, 0x40); orc.zero(APTR, 0x40)
orc.w16(0x40570+0x108, CELLS & 0xF); orc.w16(0x40570+0x10a, CELLS >> 4)
orc.w16(CELLS+0, SHRINE & 0xF); orc.w16(CELLS+2, SHRINE >> 4)
orc.w8(SHRINE+0x13, 1)   # deity index 1
orc.w16(SHRINE+0x12, 1)  # state
orc.w16(SHRINE+0, 0); orc.w16(SHRINE+2, 0)
orc.w16(0x40AC0+0xe, APTR & 0xF); orc.w16(0x40AC0+0x10, APTR >> 4)
orc.w16(0x40570+0x143, 0x1111); orc.w16(0x40570+0x145, 0x1111)
readers=set()
def hook(uc, access, address, size, value, _):
    if 0x52c1a <= address <= 0x52c2a or 0x52c6a <= address <= 0x52cc0:
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        readers.add(uc.reg_read(UC_X86_REG_CS)*16 + uc.reg_read(UC_X86_REG_IP))
orc.uc.hook_add(UC_HOOK_MEM_READ, hook)
from unicorn import UC_HOOK_CODE
import collections
ring=collections.deque(maxlen=50)
trace=[]
def code_hk(uc, addr, size, _):
    if (0x1D70F <= addr <= 0x1DA80 or 0x6800 <= addr <= 0x6900) and (not trace or trace[-1] != addr):
        trace.append(addr)
    if not hasattr(code_hk, 'jumped') and 0x42000 <= addr <= 0x44000:
        code_hk.jumped = True
        print(f"TRANSITION: entered data region at {addr:#x}; prior 24 pcs: {[hex(a) for a in list(ring)[-24:]]}")
    if addr in (0x3f026, 0x42f6e):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_CS, UC_X86_REG_IP
        cs=uc.reg_read(UC_X86_REG_CS); ip=uc.reg_read(UC_X86_REG_IP)
        print(f"landed pc={addr:#x} cs:ip={cs:04x}:{ip:04x}")
    if addr in (0x3f66, 0x3f7e, 0x3f00e):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_CS, UC_X86_REG_IP
        import struct as st
        sp=uc.reg_read(UC_X86_REG_SP); ss=uc.reg_read(UC_X86_REG_SS)
        cs=uc.reg_read(UC_X86_REG_CS); ip=uc.reg_read(UC_X86_REG_IP)
        top=st.unpack('<4H', uc.mem_read(ss*16+sp, 8))
        print(f"pc={addr:#x} cs:ip={cs:04x}:{ip:04x} ss:sp={ss:04x}:{sp:04x} top={[hex(t) for t in top]}")
    ring.append(addr)
    if addr == 0x6862:
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        import struct as st
        sp = uc.reg_read(UC_X86_REG_SP); ss = uc.reg_read(UC_X86_REG_SS)
        top = uc.mem_read(ss*16+sp, 8)
        ip2, cs2 = st.unpack('<HH', top[:4])
        print(f"retf: SS:SP={ss:04x}:{sp:04x} pops cs:ip={cs2:04x}:{ip2:04x} -> flat {cs2*16+ip2:#x}")
orc.uc.hook_add(UC_HOOK_CODE, code_hk)
try:
    orc.call_far(0x39039, [ACT & 0xF, ACT >> 4], cs=0x3874, max_insns=3_000_000)
except Exception as e:
    print(f"(run ended: {e})")
print("tier readers:", [hex(r) for r in sorted(readers)][:8] or "none")
in_fn=[hex(a) for a in trace if 0x1D70F <= a <= 0x1DA80]
print("prayer-fn path:", in_fn)
