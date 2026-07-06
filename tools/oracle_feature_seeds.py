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
CHAINS = 0x7A000
orc.zero(CHAINS, 0x6000)
for i, off in enumerate((0x0a, 0x0e, 0x12)):
    orc.w16(0x40AC0 + off, 0x0000)
    orc.w16(0x40AC0 + off + 2, (CHAINS + i * 0x2000) >> 4)
orc.stub_near(0x987F, lambda o: None)
orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
hits = []
def hook(uc, addr, size, _):
    if addr == 0xA0F9:  # just before the kind one_to(9)
        hits.append(orc.r16(0x53400) | (orc.r16(0x53402) << 16))
orc.uc.hook_add(UC_HOOK_CODE, hook)
orc.call_far(0x9E77, [], cs=0x74e, max_insns=60_000_000)
for i, h in enumerate(hits):
    print(f"orig feature {i}: entry seed {h}")
