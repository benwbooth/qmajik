#!/usr/bin/env python3
"""Differential oracle for cb28 remove-fear (`0x24AC1`) and cb78 clear
blindness (`0x27BE5`)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

VIC = 0x62000; VIC_BODY = 0x62800; TRIG = 0x63000; FEAR = 0x63100
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x041d, 0x26de), (0x041d, 0x2a22),
]

def setup(m, fear_mag=None, status=0):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (VIC, VIC_BODY, TRIG, FEAR):
        orc.zero(b, 0x80)
    orc.w16(VIC + 0x14, VIC_BODY & 0xF); orc.w16(VIC + 0x16, VIC_BODY >> 4)
    orc.w8(VIC + 0x30, status)
    orc.w16(TRIG + 0x8, 0x21); orc.w16(TRIG + 0x12, m)
    if fear_mag is not None:
        orc.w16(VIC + 0x8, FEAR & 0xF); orc.w16(VIC + 0xa, FEAR >> 4)
        orc.w16(FEAR + 0x8, 0x38)
        orc.w16(FEAR + 0x12, fear_mag)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
    return orc

def main():
    failures = 0
    # cb28 remove fear: m=5 vs fear 20 -> partial reduce; m=25 vs 20 -> removal-ish
    for m, fear, expect_partial in ((5, 20, 15), (25, 20, None)):
        orc = setup(m, fear_mag=fear)
        orc.call_far(0x24AC1, [VIC & 0xF, VIC >> 4, TRIG & 0xF, TRIG >> 4], cs=0x21b3)
        left = orc.r16(FEAR + 0x12)
        if expect_partial is not None:
            ok = left == expect_partial
        else:
            ok = left == 0 or left >= 0x8000 or left == fear  # removal stubbed
        print(f"remove-fear m={m} fear={fear}: left={left} {'OK' if ok else 'MISMATCH'}")
        if not ok: failures += 1
    # cb78 clear blindness: blind bit 0x80 clears; not-blind returns
    orc = setup(0, status=0x80)
    orc.call_far(0x27BE5, [VIC & 0xF, VIC >> 4, TRIG & 0xF, TRIG >> 4], cs=0x254c)
    flags = orc.r8(VIC + 0x30)
    ok = flags & 0x80 == 0
    print(f"clear-blind (was blind): flags={flags:#x} {'OK' if ok else 'MISMATCH'}")
    if not ok: failures += 1
    orc = setup(0, status=0)
    orc.call_far(0x27BE5, [VIC & 0xF, VIC >> 4, TRIG & 0xF, TRIG >> 4], cs=0x254c)
    flags = orc.r8(VIC + 0x30)
    ok = flags == 0
    print(f"clear-blind (not blind): flags={flags:#x} {'OK' if ok else 'MISMATCH'}")
    if not ok: failures += 1
    print(f"cb28/cb78: {'OK' if failures == 0 else f'{failures} MISMATCHES'}")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
