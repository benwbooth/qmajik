import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn import UC_HOOK_MEM_READ

ACT = 0x62000; BODY = 0x62800
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x0d01, 0x05e5), (0x041d, 0x2648),
]
orc = Oracle()
for seg, off in STUBS:
    orc.stub_far(seg, off, lambda o: None)
orc.zero(ACT, 0x80); orc.zero(BODY, 0x80)
orc.w16(ACT + 0x14, BODY & 0xF); orc.w16(ACT + 0x16, BODY >> 4)
orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
readers = set()
def hook(uc, access, address, size, value, _):
    if 0x52e80 <= address <= 0x52f60:
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        cs = uc.reg_read(UC_X86_REG_CS); ip = uc.reg_read(UC_X86_REG_IP)
        readers.add(cs * 16 + ip)
orc.uc.hook_add(UC_HOOK_MEM_READ, hook)
try:
    orc.call_far(0x194A4, [ACT & 0xF, ACT >> 4], cs=0x127b, max_insns=5_000_000)
except Exception as e:
    print(f"(run ended: {e})")
print("calendar-region readers:", [hex(r) for r in sorted(readers)][:10] or "none")
