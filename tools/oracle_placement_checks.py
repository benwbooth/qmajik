#!/usr/bin/env python3
"""Differential oracle: run ORIGINAL functions byte-exactly and compare to the
Rust port's decoded rules.

Verifies:
1. 74e:2374 bounds validator == (1..=0x62, 1..=0x30).
2. 0af5:1b6a teleport-destination validator's bounds/terrain gates.
3. The command resist rule threshold at 0x22989 is score > 13 (indirectly via
   the effect-score stub is out of scope here; bounds-only functions are pure).
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

def main():
    orc = Oracle()

    # --- 1) 74e:2374 bounds validator (pure function of (x, y)). ---
    BOUNDS = 0x9854
    failures = 0
    for x in (0, 1, 2, 0x30, 0x62, 0x63, 0x64, 0xff):
        for y in (0, 1, 2, 0x2f, 0x30, 0x31, 0x40):
            orc.reset()
            ax = orc.call_far(BOUNDS, args=(x, y))
            if isinstance(ax, tuple):
                ax = ax[0]
            expected = 1 if (1 <= x <= 0x62 and 1 <= y <= 0x30) else 0
            if ax != expected:
                print(f"BOUNDS MISMATCH x={x:#x} y={y:#x}: original={ax} port-rule={expected}")
                failures += 1
    print(f"74e:2374 bounds validator: {'OK' if failures == 0 else f'{failures} MISMATCHES'}"
          f" (56 boundary cases)")

    # --- 2) 0af5:1b6a destination validator: bounds + terrain gates. ---
    # Build a tile grid: [4057:0x108] far ptr -> a fake tile array; terrain
    # word +0x6 per tile; actor/item chain heads zero.
    DEST = 0xCABA
    TILE_BASE = 0x80000
    orc2 = Oracle()
    def setup(orc):
        orc.w16(0x40570 + 0x108, TILE_BASE % 16 if TILE_BASE % 16 else 0)
        # far pointer: offset, segment
        orc.w16(0x40570 + 0x108, 0x0000)
        orc.w16(0x40570 + 0x10a, TILE_BASE // 16)
        orc.zero(TILE_BASE, 0x190 * 0x64)
    fails2 = 0
    cases = [
        # (x, y, terrain, expect)
        (0, 10, 2, 0),      # x below bounds
        (10, 0, 2, 0),      # y below bounds
        (0x64, 10, 2, 0),   # x above bounds
        (10, 0x32, 2, 0),   # y above bounds
        (10, 10, 2, 1),     # open floor in range
        (10, 10, 3, 0),     # wall
        (10, 10, 8, 0),     # hard wall
    ]
    for x, y, terrain, expect in cases:
        orc2.reset()
        setup(orc2)
        if 0 <= x < 100 and 0 <= y < 50:
            orc2.w16(TILE_BASE + x * 0x190 + y * 8 + 6, terrain)
        ax = orc2.call_far(DEST, args=(x, y))
        if isinstance(ax, tuple):
            ax = ax[0]
        if ax != expect:
            print(f"DEST MISMATCH x={x} y={y} terrain={terrain}: original={ax} expected={expect}")
            fails2 += 1
    print(f"0af5:1b6a destination validator: {'OK' if fails2 == 0 else f'{fails2} MISMATCHES'}"
          f" ({len(cases)} cases)")

    return 0 if (failures == 0 and fails2 == 0) else 1

if __name__ == "__main__":
    raise SystemExit(main())
