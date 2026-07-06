#!/usr/bin/env python3
"""Differential oracle for the advancement helper (`0f48:1724` = 0x10BA4):
threshold growth (doubling below 0x40000, +0x40000 per later rank), the
gate order, and the 0x1e power cap — against the ported progression rules."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACT = 0x62000; BODY = 0x62800
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x3874, 0x01e4), (0x3874, 0x028c), (0x074e, 0x026e),
    (0x041d, 0x2521), (0x21b3, 0x00f9), (0x21b3, 0x01cb),
]

def threshold(base, power):
    t = base
    for _ in range(power):
        if t < 0x40000:
            t *= 2
        else:
            t += 0x40000
    return t

def run(archetype, power, xp):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (ACT, BODY):
        orc.zero(b, 0x80)
    orc.w16(ACT + 0x14, BODY & 0xF); orc.w16(ACT + 0x16, BODY >> 4)
    orc.w8(ACT + 0x26, archetype)
    orc.w8(ACT + 0x28, power)
    orc.w16(BODY + 0x14, xp & 0xFFFF); orc.w16(BODY + 0x16, xp >> 16)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
    orc.call_far(0x10BA4, [ACT & 0xF, ACT >> 4], cs=0x0f48)
    return orc.r8(ACT + 0x28)

# The ported table (progression.rs) and rule: base doubled (power-1)
# times below 0x40000, then +0x40000 per rank.
BASES = [1, 20, 35, 45, 45, 45, 50, 35, 35, 35, 10, 20, 25, 45, 25, 45, 10, 10, 10, 10, 50, 50]

def ported_threshold(archetype, power):
    t = BASES[archetype]
    for _ in range(max(0, power - 1)):
        t = t * 2 if t < 0x40000 else t + 0x40000
    return t

def main():
    failures = 0
    for archetype in (1, 2, 7, 10):
        for power in (1, 3, 5):
            lo, hi = 1, 0x7FFFFFF
            while lo < hi:
                mid = (lo + hi) // 2
                if run(archetype, power, mid) > power:
                    hi = mid
                else:
                    lo = mid + 1
            want = ported_threshold(archetype, power)
            ok = lo == want
            print(f"archetype={archetype} power={power}: flip={lo:#x} ported={want:#x} {'OK' if ok else 'MISMATCH'}")
            if not ok: failures += 1
    # the 0x1e power cap: xp huge at power 0x1e must NOT advance
    got = run(1, 0x1e, 0x7FFFFFF)
    ok = got == 0x1e
    print(f"power cap 0x1e: power stays {got:#x} {'OK' if ok else 'MISMATCH'}")
    if not ok: failures += 1
    print(f"advancement (0f48:1724 via 0x10ECB path): {'OK' if failures == 0 else f'{failures} MISMATCHES'}")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
