import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle_mapgen_check import STUBS, GRID  # STUBS now includes 0d01:000d
from emu_oracle import Oracle
from unicorn import UC_HOOK_MEM_WRITE, UC_HOOK_CODE

orc = Oracle()
for seg, off in STUBS:
    orc.stub_far(seg, off, lambda o: None)
orc.stub_near(0x987F, lambda o: None)
orc.zero(GRID, 100 * 0x190)
orc.w16(0x40570 + 0x108, 0x0000)
orc.w16(0x40570 + 0x10a, GRID >> 4)
orc.w16(0x40570 + 0x120, 75)
CHAINS = 0x7A000
orc.zero(CHAINS, 0x6000)
for i, off in enumerate((0x0a, 0x0e, 0x12)):
    orc.w16(0x40AC0 + off, 0x0000)
    orc.w16(0x40AC0 + off + 2, (CHAINS + i * 0x2000) >> 4)
orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
count = [0]; floors = [0]; last_floor_at = [0]; writers = {}
def code_hook(uc, addr, size, _):
    count[0] += 1
writes = []
def mem_hook(uc, access, address, size, value, _):
    if GRID <= address < GRID + 100*0x190 and (address - GRID) % 8 == 6 and value in (2, 6, 8):
        floors[0] += 1
        last_floor_at[0] = count[0]
        rel = address - GRID
        x = rel // 0x190
        y = (rel % 0x190) // 8
        seed_now = orc.r16(0x53400) | (orc.r16(0x53402) << 16)
        writes.append((x, y, seed_now, value))
orc.uc.hook_add(UC_HOOK_CODE, code_hook)
orc.uc.hook_add(UC_HOOK_MEM_WRITE, mem_hook)
try:
    orc.call_far(0x9E77, [], cs=0x74e, max_insns=60_000_000)
    print(f"completed at {count[0]}")
except Exception as e:
    print(f"capped at {count[0]}")
print(f"floor-2 writes: {floors[0]}, last at instruction {last_floor_at[0]}")
import os
out = os.environ.get("FLOORLOG")
if out:
    with open(out, "w") as f:
        for x, y, sd, v in writes:
            f.write(f"{x},{y},{sd},{v}\n")
    print(f"timeline written to {out}")
