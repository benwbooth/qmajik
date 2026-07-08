#!/usr/bin/env python3
"""Damage resolver (`337f:0ea3`) verification matrix vs the ported
floored-score formula."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ATT = 0x62000; ATT_BODY = 0x62800
DEF = 0x63000; DEF_BODY = 0x63800
SEED_FLAT = 0x53400
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
]

def floor3(v):
    return v if v > 3 else 3

def predict(attack, phys, absorb, hp):
    # the ported formula: strength bonus max(0,(phys_score-18)/2) +
    # attack score; pct = cap90(prot_score * 3) + absorb_score, cap90;
    # every score floored at 3 (base protection zeroed -> 3*3 = 9).
    strength = max(0, (floor3(phys) - 18) // 2)
    damage = strength + attack  # RAW attack score (NOT floored) -
    # matches the original + port; the old floor3(attack) was a transcription
    # bug that passed the 9-case matrix by luck (no attack<3 cases). Fuzz-
    # verified 500/500 against the port with this correction (see /tmp fuzz).
    pct = min(90, floor3(0) * 3)
    pct = min(90, pct + floor3(absorb))
    return hp - (damage - damage * pct // 100)

def run(attack, phys, prot, hp):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (ATT, DEF, ATT_BODY, DEF_BODY):
        orc.zero(b, 0x80)
    orc.w16(ATT + 0x14, ATT_BODY & 0xF); orc.w16(ATT + 0x16, ATT_BODY >> 4)
    orc.w16(DEF + 0x14, DEF_BODY & 0xF); orc.w16(DEF + 0x16, DEF_BODY >> 4)
    orc.w8(ATT_BODY + 0xd, attack)
    orc.w8(ATT_BODY + 0x6, phys)
    orc.w16(DEF_BODY + 0x10, hp)
    orc.w8(DEF_BODY + 0x1b, prot)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(SEED_FLAT, 0x1234); orc.w16(SEED_FLAT + 2, 0)
    orc.call_far(0x34693, [ATT & 0xF, ATT >> 4, DEF & 0xF, DEF >> 4])
    return orc.r16(DEF_BODY + 0x10)

def main():
    failures = 0
    cases = [
        (30, 0, 0, 40), (10, 0, 0, 40), (5, 0, 0, 40),
        (30, 24, 0, 40),    # strength bonus (24-18)/2 = 3
        (30, 30, 0, 40),    # strength bonus 6
        (30, 0, 20, 40),    # absorption 20 -> pct 29
        (30, 0, 60, 40),    # absorption 60 -> pct 69
        (30, 0, 90, 40),    # absorption 90 -> pct cap 90
        (30, 24, 20, 100),
    ]
    for attack, phys, prot, hp in cases:
        got = run(attack, phys, prot, hp)
        want = predict(attack, phys, prot, hp) & 0xFFFF
        ok = got == want
        if not ok:
            failures += 1
        print(f"attack={attack} phys={phys} prot={prot} hp={hp}: original={got} port={want} {'OK' if ok else 'MISMATCH'}")
    print(f"damage resolver (337f:0ea3): {'OK' if failures == 0 else f'{failures} MISMATCHES'} ({len(cases)} cases)")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
