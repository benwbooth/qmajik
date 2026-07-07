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
    CELLS = 0x64000
    orc.zero(CELLS, 0x8000)
    orc.w16(G+0x108, CELLS & 0xF); orc.w16(G+0x10a, CELLS >> 4)
    orc.w16(G+0x120, depth)
    orc.w16(0x53400, seed & 0xFFFF); orc.w16(0x53402, seed >> 16)
    try:
        orc.call_far(0xE3BE, [depth], cs=0x0d01, max_insns=8_000_000)
    except Exception as e:
        return f"crash:{e}"
    # count nonzero cells (placements)
    n = 0
    for idx in range(0, 0x8000, 8):
        if orc.r16(0x64000+idx) or orc.r16(0x64000+idx+4):
            n += 1
    return n

print("depth 75 seed 0x1234:", run(75, 0x1234))
