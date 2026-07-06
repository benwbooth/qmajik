import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle_mapgen_check import STUBS, GRID
from emu_oracle import Oracle
from unicorn import UC_HOOK_CODE

orc = Oracle()
for seg, off in STUBS:
    orc.stub_far(seg, off, lambda o: None)
orc.zero(GRID, 100 * 0x190)
orc.w16(0x40570 + 0x108, 0x0000)
orc.w16(0x40570 + 0x10a, GRID >> 4)
orc.w16(0x40570 + 0x120, 75)
orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
count = [0]
trail = []
def hook(uc, addr, size, _):
    count[0] += 1
    if not trail or abs(addr - trail[-1][0]) > 0x300:
        trail.append((addr, count[0]))
        if len(trail) > 16: trail.pop(0)
orc.uc.hook_add(UC_HOOK_CODE, hook)
try:
    orc.call_far(0x9E77, [], cs=0x74e, max_insns=50_000_000)
    print(f"completed after {count[0]} instructions")
except Exception as e:
    print(f"stopped at {count[0]}: {e}")
print("trail:", [(hex(a), n) for a, n in trail])
