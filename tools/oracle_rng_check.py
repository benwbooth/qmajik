#!/usr/bin/env python3
"""Differential oracle: the ORIGINAL rand() (`3eff:001e`, flat 0x3F00E) run
byte-exactly vs the ported Borland step seed*0x015A4E35+1 >> 16 & 0x7FFF."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

SEED_FLAT = 0x53400  # [5340:0000] 32-bit seed

def port_step(seed):
    seed = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
    return seed, (seed >> 16) & 0x7FFF

def main():
    orc = Oracle()
    failures = 0
    for initial in (1, 0x1234, 0xDEADBEEF, 0x2345, 99991):
        orc.reset()
        orc.w16(SEED_FLAT, initial & 0xFFFF)
        orc.w16(SEED_FLAT + 2, (initial >> 16) & 0xFFFF)
        seed = initial & 0xFFFFFFFF
        for step in range(64):
            ax = orc.call_far(0x3F00E, args=())
            if isinstance(ax, tuple):
                ax = ax[0]
            seed, expect = port_step(seed)
            if ax != expect:
                print(f"RNG MISMATCH seed0={initial:#x} step={step}: original={ax:#x} port={expect:#x}")
                failures += 1
                break
    print(f"original rand() vs ported Rng: {'OK' if failures == 0 else 'MISMATCHES'}"
          f" (5 seeds x 64 steps)")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
