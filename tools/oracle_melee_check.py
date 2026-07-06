#!/usr/bin/env python3
"""Differential oracle for the melee hit-attempt resolver (`34f9:00dd` =
0x3506D): synthesized attacker/defender with body records and empty
child/equipment lists, run across seeds with the LIVE rand — the original's
hit/miss must match the ported rule: roll one_to(100) strictly below the
clamped threshold (attacker body to-hit; clamp 6..=95)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ATT = 0x62000; ATT_BODY = 0x62800
DEF = 0x63000; DEF_BODY = 0x63800
SEED_FLAT = 0x53400

def port_rand(seed):
    seed = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
    return seed, (seed >> 16) & 0x7FFF

def clamp(t):
    if t <= 5: return 6
    if t > 95: return 95
    return t

STUBS = [
    (0x3625, 0x1249),  # sound
    (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e),
    (0x3fde, 0x000f),
    (0x3874, 0x000a),
]

def run_case(seed, to_hit):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for base in (ATT, DEF, ATT_BODY, DEF_BODY):
        orc.zero(base, 0x80)
    orc.w16(ATT + 0x14, ATT_BODY & 0xF); orc.w16(ATT + 0x16, ATT_BODY >> 4)
    orc.w16(DEF + 0x14, DEF_BODY & 0xF); orc.w16(DEF + 0x16, DEF_BODY >> 4)
    orc.w8(ATT_BODY + 0xc, to_hit)
    # current-actor globals: neither, to skip message branches
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(SEED_FLAT, seed & 0xFFFF); orc.w16(SEED_FLAT + 2, seed >> 16)
    ax, _ = orc.call_far(0x3506D, [ATT & 0xF, ATT >> 4, DEF & 0xF, DEF >> 4])
    return ax

def main():
    failures = 0
    checked = 0
    for to_hit in (6, 50, 95):
        for seed in (1, 0x1234, 77, 500, 9001):
            ax = run_case(seed, to_hit)
            # ported prediction: first one_to(100) from this seed.
            # threshold = to_hit + atk_cp_score(3) - def_cp_score(3)
            #           + defender_status_mod_score(3) = to_hit + 3
            # (each effect score floors at 3 — the min-3 clamp in
            # `2bd6:2296`, which this oracle run DISCOVERED and which is
            # now ported into effect_score; both actors share a tile so
            # the LOS check passes and no unseen bonus applies).
            s, raw = port_rand(seed)
            roll = raw % 100 + 1
            expect_hit = roll < clamp(to_hit + 3)
            got_hit = ax != 0
            checked += 1
            if got_hit != expect_hit:
                print(f"MELEE MISMATCH to_hit={to_hit} seed={seed}: roll={roll} original_hit={got_hit} port_hit={expect_hit}")
                failures += 1
    print(f"melee hit resolver (34f9:00dd): {'OK' if failures == 0 else 'MISMATCHES'} ({checked} cases)")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
