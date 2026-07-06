#!/usr/bin/env python3
"""Differential oracle for the fear resist helper (`0x24B5D`):
resisted iff one_to(100) + M < courage-score (kind-0x2a children) + power."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

VIC = 0x62000; VIC_BODY = 0x62800; COURAGE = 0x63100
SEED_FLAT = 0x53400
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x041d, 0x26de), (0x041d, 0x2521), (0x21b3, 0x00f9), (0x21b3, 0x01cb),
]

def port_rand(seed):
    seed = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
    return seed, (seed >> 16) & 0x7FFF

def run(seed, m, power, courage_mag):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (VIC, VIC_BODY, COURAGE):
        orc.zero(b, 0x80)
    orc.w16(VIC + 0x14, VIC_BODY & 0xF); orc.w16(VIC + 0x16, VIC_BODY >> 4)
    orc.w8(VIC + 0x28, power)
    if courage_mag:
        orc.w16(VIC + 0x8, COURAGE & 0xF); orc.w16(VIC + 0xa, COURAGE >> 4)
        orc.w16(COURAGE + 0x8, 0x2a)
        orc.w16(COURAGE + 0x12, courage_mag)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(SEED_FLAT, seed & 0xFFFF); orc.w16(SEED_FLAT + 2, seed >> 16)
    ax, _ = orc.call_far(0x24B5D, [VIC & 0xF, VIC >> 4, m], cs=0x21b3)
    return ax

def main():
    failures = 0
    checked = 0
    for seed in (1, 77, 500, 0x1234, 9001):
        for m, power, courage in ((0, 50, 0), (30, 50, 0), (0, 20, 40), (50, 90, 0)):
            ax = run(seed, m, power, courage)
            s, raw = port_rand(seed)
            roll = raw % 100 + 1
            # 2bd6:14fc walks kind-0x2a children (raw sum, no floor assumed)
            expect_resist = (roll + m) < (courage + power)
            got_resist = ax != 0
            checked += 1
            if got_resist != expect_resist:
                print(f"FEAR MISMATCH seed={seed} m={m} pw={power} cr={courage}: roll={roll} original={got_resist} port={expect_resist} ax={ax}")
                failures += 1
    print(f"fear resist (0x24B5D): {'OK' if failures == 0 else f'{failures} MISMATCHES'} ({checked} cases)")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
