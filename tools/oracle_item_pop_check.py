"""Execution-verify the item populator (0d01:13ae = 0xE3BE) placement count."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570

def run(depth, seed):
    orc = Oracle()
    orc.stub_far(0x074e, 0x030b, lambda o: None)
    orc.stub_far(0x074e, 0x061e, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    # allocator free list (generous)
    FREE = 0x70000
    orc.zero(FREE, 0x4000)
    for i in range(120):
        rec = FREE + i*0x80
        nxt = FREE + (i+1)*0x80 if i < 119 else 0
        orc.w16(rec+0, nxt & 0xF if nxt else 0); orc.w16(rec+2, nxt >> 4 if nxt else 0)
    orc.w16(0x513B0+0x1be, FREE & 0xF); orc.w16(0x513B0+0x1c0, FREE >> 4)
    # compose: run the GENERATOR first (mapgen-harness setup), then populate
    GRID = 0x80000
    orc.zero(GRID, 100 * 0x190)
    orc.w16(G+0x108, 0x0000); orc.w16(G+0x10a, GRID >> 4)
    CHAINS = 0x7A000
    orc.zero(CHAINS, 0x6000)
    for i, off in enumerate((0x0a, 0x0e, 0x12)):
        orc.w16(0x40AC0+off, 0x0000)
        orc.w16(0x40AC0+off+2, (CHAINS + i*0x2000) >> 4)
    orc.stub_far(0x0d01, 0x000d, lambda o: None)
    orc.stub_far(0x0d01, 0x172c, lambda o: None)
    orc.stub_far(0x0d01, 0x17b6, lambda o: None)
    orc.stub_near(0x987F, lambda o: None)
    orc.w16(G+0x120, depth)
    orc.w16(0x53400, seed & 0xFFFF); orc.w16(0x53402, seed >> 16)
    try:
        orc.call_far(0x9E77, [], cs=0x74e, max_insns=50_000_000)
        orc.call_far(0xE3BE, [depth], cs=0x0d01, max_insns=20_000_000)
    except Exception as e:
        return f"crash:{e}"
    # count item-chain placements in the generated grid cells
    n = 0
    for idx in range(0, 100*0x190, 8):
        if orc.r16(GRID+idx) or orc.r16(GRID+idx+2):
            n += 1
    return n

print("depth 75 seed 0x1234:", run(75, 0x1234))
