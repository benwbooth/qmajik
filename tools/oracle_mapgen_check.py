#!/usr/bin/env python3
"""THE FULL-MAP DIFFERENTIAL: run the ORIGINAL map generator (`09e77`,
cs 0x74e) with a seeded rand and dump the tile word6 grid."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

GRID = 0x70000
STUBS = [
    (0x3625, 0x1249), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x074e, 0x030b), (0x074e, 0x061e),
    # The object spawner consumes a VARIABLE number of rand draws; stub it
    # for the walk-only differential (the spawner's own draw model is a
    # separate port target).
    (0x0d01, 0x000d),
    # The star-center / feature-population placements — object subsystem,
    # stubbed for the terrain-only differential.
    (0x0d01, 0x172c), (0x0d01, 0x17b6),
]

def run(seed):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    # The LAIR feature (kind 9, near-called 0x987f) writes no terrain at
    # depth > 7 but rolls internally — neutralized for the terrain diff.
    orc.stub_near(0x987F, lambda o: None)
    orc.zero(GRID, 100 * 0x190)
    orc.w16(0x40570 + 0x108, 0x0000)
    orc.w16(0x40570 + 0x10a, GRID >> 4)
    # The record-chain-by-slot tables ([40ac:0x0a] actors, [40ac:0x0e] items,
    # [40ac:0x12] tile effects) must be mapped to zeroed scratch — the
    # feature placement requires a NULL chain entry per candidate tile.
    CHAINS = 0x7A000
    orc.zero(CHAINS, 0x6000)
    for i, off in enumerate((0x0a, 0x0e, 0x12)):
        orc.w16(0x40AC0 + off, 0x0000)
        orc.w16(0x40AC0 + off + 2, (CHAINS + i * 0x2000) >> 4)
    orc.w16(0x40570 + 0x120, 75)     # depth
    orc.w16(0x53400, seed & 0xFFFF); orc.w16(0x53402, seed >> 16)
    orc.call_far(0x9E77, [], cs=0x74e, max_insns=50_000_000)
    grid = []
    for x in range(100):
        row = []
        for y in range(50):
            row.append(orc.r16(GRID + x * 0x190 + y * 8 + 6))
        grid.append(row)
    return grid

def main():
    seed = int(sys.argv[1]) if len(sys.argv) > 1 else 0x1234
    grid = run(seed)
    from collections import Counter
    c = Counter(v for row in grid for v in row)
    print(f"seed={seed:#x} histogram: {dict(sorted(c.items()))}")
    out = os.environ.get("MAPOUT")
    if out:
        with open(out, "w") as f:
            for x in range(100):
                f.write(",".join(str(v) for v in grid[x]) + "\n")
        print(f"grid written to {out}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
