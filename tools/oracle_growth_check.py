#!/usr/bin/env python3
"""Differential oracle for the advancement GROWTH side effects
(`0f48:1724` success path): hp gain = one_to(constitution)/3 + 3 added to
max hp (body +0xe), with the live rand stream."""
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

def port_rand(seed):
    seed = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
    return seed, (seed >> 16) & 0x7FFF

def run(seed, archetype, power, xp, constitution, intelligence):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (ACT, BODY):
        orc.zero(b, 0x80)
    orc.w16(ACT + 0x14, BODY & 0xF); orc.w16(ACT + 0x16, BODY >> 4)
    orc.w8(ACT + 0x26, archetype)
    orc.w8(ACT + 0x28, power)
    orc.w8(BODY + 0x2, constitution)
    orc.w8(BODY + 0x3, intelligence)
    orc.w16(BODY + 0x14, xp & 0xFFFF); orc.w16(BODY + 0x16, xp >> 16)
    orc.w16(BODY + 0xe, 20)  # max hp
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(0x53400, seed & 0xFFFF); orc.w16(0x53402, seed >> 16)
    orc.call_far(0x10BA4, [ACT & 0xF, ACT >> 4], cs=0x0f48)
    end = orc.r16(0x53400) | (orc.r16(0x53402) << 16)
    return orc.r8(ACT + 0x28), orc.r16(BODY + 0xe), end

def main():
    failures = 0
    # archetype 10 (base 10): power 1 xp 15 -> exactly one advancement.
    # Draw order observed: (1) mana roll, (2) THE HP ROLL one_to(con),
    # (3) the sturdiness roll. hp gain = one_to(con)/3 + 3 (the ported
    # actor_advancement_hit_point_gain).
    CON = 12
    for seed in (1, 77, 0x1234, 555, 9001):
        power, max_hp, end = run(seed, 10, 1, 15, CON, 9)
        s = seed; draws = []
        while s != end and len(draws) < 12:
            s, raw = port_rand(s)
            draws.append(raw)
        hp_roll = draws[1] % CON + 1
        want = 20 + hp_roll // 3 + 3
        ok = power == 2 and max_hp == want and len(draws) == 3
        print(f"seed={seed}: power={power} max_hp={max_hp} want={want} draws={len(draws)} {'OK' if ok else 'MISMATCH'}")
        if not ok: failures += 1
    print(f"advancement growth (0f48:1724): {'OK' if failures == 0 else f'{failures} MISMATCHES'}")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
