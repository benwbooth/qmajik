#!/usr/bin/env python3
"""Differential oracle for the connected-hit damage resolver (`337f:0ea3` =
0x34693): synthesized attacker/defender, ported prediction with the min-3
score floors, strength bonus max(0,(phys-18)/2), non-current defender
protection x3, percent cap 90, reduction = damage*pct/100."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ATT = 0x62000; ATT_BODY = 0x62800
DEF = 0x63000; DEF_BODY = 0x63800
SEED_FLAT = 0x53400

STUBS = [
    (0x3625, 0x1249),
    (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e),
    (0x3fde, 0x000f), (0x3874, 0x000a),
]

def floor3(v):
    return v if v > 3 else 3

def predict(attack_damage, phys, base_prot, hp):
    strength = max(0, (floor3(phys) - 18) // 2)
    damage = strength + floor3(attack_damage)
    pct = min(90, floor3(base_prot) * 3)          # non-current defender x3
    pct = min(90, pct + floor3(0))                 # + absorption (floored 3)
    reduction = damage * pct // 100
    return hp - (damage - reduction)

def run_case(attack_damage, phys, base_prot, hp):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for base in (ATT, DEF, ATT_BODY, DEF_BODY):
        orc.zero(base, 0x80)
    orc.w16(ATT + 0x14, ATT_BODY & 0xF); orc.w16(ATT + 0x16, ATT_BODY >> 4)
    orc.w16(DEF + 0x14, DEF_BODY & 0xF); orc.w16(DEF + 0x16, DEF_BODY >> 4)
    orc.w8(ATT_BODY + 0xa, attack_damage)   # attack damage byte? probe offsets
    orc.w8(ATT_BODY + 0x7, phys)
    orc.w16(DEF_BODY + 0x10, hp)
    orc.w8(DEF_BODY + 0x1a, base_prot)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(SEED_FLAT, 0x1234); orc.w16(SEED_FLAT + 2, 0)
    orc.call_far(0x34693, [ATT & 0xF, ATT >> 4, DEF & 0xF, DEF >> 4])
    return orc.r16(DEF_BODY + 0x10)

def main():
    # First: field-probe which body byte is the attack-damage base by
    # sweeping a value and watching the hp delta.
    base_hp = run_case(0, 0, 0, 40)
    print(f"zeroed case: hp 40 -> {base_hp}")
    for off in (0x8, 0x9, 0xa, 0xb, 0xd, 0xe):
        orc_delta = None
        # patch via run with the byte set through attack_damage param path:
        # temporarily reuse run_case but poke offset directly
        orc = Oracle()
        for seg, o_ in STUBS:
            orc.stub_far(seg, o_, lambda o: None)
        for b in (ATT, DEF, ATT_BODY, DEF_BODY):
            orc.zero(b, 0x80)
        orc.w16(ATT + 0x14, ATT_BODY & 0xF); orc.w16(ATT + 0x16, ATT_BODY >> 4)
        orc.w16(DEF + 0x14, DEF_BODY & 0xF); orc.w16(DEF + 0x16, DEF_BODY >> 4)
        orc.w8(ATT_BODY + off, 30)
        orc.w16(DEF_BODY + 0x10, 40)
        orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
        orc.w16(SEED_FLAT, 0x1234); orc.w16(SEED_FLAT + 2, 0)
        orc.call_far(0x34693, [ATT & 0xF, ATT >> 4, DEF & 0xF, DEF >> 4])
        hp = orc.r16(DEF_BODY + 0x10)
        print(f"attacker body+{off:#x}=30: hp -> {hp}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
