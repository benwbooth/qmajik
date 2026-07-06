import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle_mapgen_check import STUBS, GRID
from emu_oracle import Oracle
from unicorn import UC_HOOK_MEM_WRITE, UC_HOOK_CODE

orc = Oracle()
for seg, off in STUBS:
    orc.stub_far(seg, off, lambda o: None)
orc.zero(GRID, 100 * 0x190)
orc.w16(0x40570 + 0x108, 0x0000)
orc.w16(0x40570 + 0x10a, GRID >> 4)
orc.w16(0x40570 + 0x120, 75)
orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
count = [0]; floors = [0]; last_floor_at = [0]; writers = {}
def code_hook(uc, addr, size, _):
    count[0] += 1
def mem_hook(uc, access, address, size, value, _):
    if GRID <= address < GRID + 100*0x190 and (address - GRID) % 8 == 6 and value == 2:
        floors[0] += 1
        last_floor_at[0] = count[0]
        ip = uc.reg_read(3)  # not reliable; skip
orc.uc.hook_add(UC_HOOK_CODE, code_hook)
orc.uc.hook_add(UC_HOOK_MEM_WRITE, mem_hook)
try:
    orc.call_far(0x9E77, [], cs=0x74e, max_insns=8_000_000)
    print(f"completed at {count[0]}")
except Exception as e:
    print(f"capped at {count[0]}")
print(f"floor-2 writes: {floors[0]}, last at instruction {last_floor_at[0]}")
