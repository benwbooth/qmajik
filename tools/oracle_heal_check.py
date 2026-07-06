#!/usr/bin/env python3
"""Differential oracle for cb95 heal (`0x21F41`, cs 0x21b3): undead families
(3/5/6/9) take `1 + (M/6+1)d6` damage from healing; others heal
`max_hp * M / 30` clamped to max."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

VIC = 0x62000; VIC_BODY = 0x62800; TRIG = 0x63000
FAMILY_OFF = 0x27  # the family/kind byte (actor +0x27); +0x26 is the record type (7=creature)
SEED_FLAT = 0x53400
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x041d, 0x26de), (0x0f48, 0x1a4b),  # death helper stubbed
]

def port_rand(seed):
    seed = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
    return seed, (seed >> 16) & 0x7FFF

def run(seed, m, family, hp, max_hp):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (VIC, VIC_BODY, TRIG):
        orc.zero(b, 0x80)
    orc.w16(VIC + 0x14, VIC_BODY & 0xF); orc.w16(VIC + 0x16, VIC_BODY >> 4)
    orc.w8(VIC + FAMILY_OFF, family)
    orc.w16(VIC_BODY + 0x10, hp)
    orc.w16(VIC_BODY + 0xe, max_hp)
    orc.w16(TRIG + 0x8, 0x0b)     # a heal-family descriptor kind
    orc.w16(TRIG + 0x12, m)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(SEED_FLAT, seed & 0xFFFF); orc.w16(SEED_FLAT + 2, seed >> 16)
    orc.call_far(0x21F41, [VIC & 0xF, VIC >> 4, TRIG & 0xF, TRIG >> 4], cs=0x21b3)
    end = orc.r16(SEED_FLAT) | (orc.r16(SEED_FLAT + 2) << 16)
    return orc.r16(VIC_BODY + 0x10), end

def predict_heal(m, hp, max_hp):
    heal = max_hp * m // 30
    return min(max_hp, hp + max(0, heal))

def predict_harm(seed, m, hp):
    damage = 1
    for _ in range(max(1, m // 6 + 1)):
        seed, raw = port_rand(seed)
        damage += raw % 6 + 1
    return (hp - damage) & 0xFFFF, seed

def main():
    failures = 0
    # living-target heals (family 1)
    for m, hp, max_hp in ((10, 20, 60), (30, 5, 60), (30, 55, 60), (3, 20, 60)):
        got, _ = run(1, m, 1, hp, max_hp)
        want = predict_heal(m, hp, max_hp)
        ok = got == want
        if not ok: failures += 1
        print(f"heal m={m} hp={hp}/{max_hp}: original={got} port={want} {'OK' if ok else 'MISMATCH'}")
    # undead harm (family 3)
    for seed, m in ((1, 10), (77, 20), (500, 5)):
        got, end = run(seed, m, 3, 40, 60)
        want, want_seed = predict_harm(seed, m, 40)
        ok = got == want and end == want_seed
        if not ok:
            s = seed; n = 0
            while s != end and n < 20: s, _ = port_rand(s); n += 1
            print(f"harm seed={seed} m={m}: original={got} draws={n}; port={want}")
            failures += 1
        else:
            print(f"harm seed={seed} m={m}: OK")
    print(f"cb95 heal (0x21F41): {'OK' if failures == 0 else f'{failures} MISMATCHES'}")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
