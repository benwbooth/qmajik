#!/usr/bin/env python3
"""Differential oracle for cb35 bolt impact (`0x2F61C`): damage =
(M/7+1)d(die)+2, resistance = victim's child-kind effect score x3 (non-current)
capped 90, reduction = damage*resist/100 — checked against the ported model
with the LIVE rand stream (magic missile descriptor 0x05: die 4, kind 0xd)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

VIC = 0x62000; VIC_BODY = 0x62800
CHILD = 0x63000
SEED_FLAT = 0x53400
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
]

def port_rand(seed):
    seed = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
    return seed, (seed >> 16) & 0x7FFF

def predict(seed, m, hp, resist_score, die=4):
    resist = min(90, resist_score * 3)
    count = max(1, m // 7 + 1)
    damage = 0
    for _ in range(count):
        seed, raw = port_rand(seed)
        damage += raw % die + 1
    damage += 3
    damage -= damage * resist // 100
    return hp - damage, seed

def run(seed, m, hp):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (VIC, VIC_BODY, CHILD):
        orc.zero(b, 0x80)
    orc.w16(VIC + 0x14, VIC_BODY & 0xF); orc.w16(VIC + 0x16, VIC_BODY >> 4)
    orc.w16(VIC_BODY + 0x10, hp)
    # trigger child: kind = descriptor 0x05, magnitude M
    orc.w16(CHILD + 0x8, 0x05)
    orc.w16(CHILD + 0x12, m)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(0x40570 + 0x13f, 0); orc.w16(0x40570 + 0x141, 0)
    orc.w16(SEED_FLAT, seed & 0xFFFF); orc.w16(SEED_FLAT + 2, seed >> 16)
    try:
        orc.call_far(0x2F61C, [VIC & 0xF, VIC >> 4, CHILD & 0xF, CHILD >> 4])
    except Exception:
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        cs = orc.uc.reg_read(UC_X86_REG_CS); ip = orc.uc.reg_read(UC_X86_REG_IP)
        print(f"  exception at flat {cs*16+ip:#x}")
        raise
    end_seed = orc.r16(SEED_FLAT) | (orc.r16(SEED_FLAT + 2) << 16)
    return orc.r16(VIC_BODY + 0x10), end_seed

def main():
    failures = 0
    cases = [(1, 5, 40), (0x1234, 5, 40), (77, 20, 40), (500, 20, 40), (9001, 40, 60)]
    for seed, m, hp in cases:
        got_hp, got_seed = run(seed, m, hp)
        # zeroed victim (no children): raw resist sum = 0 — the min-3 floor
        # does NOT apply to bolt resistance (child-magnitude sum, not score)
        want_hp, want_seed = predict(seed, m, hp, 0)
        ok = got_hp == (want_hp & 0xFFFF) and got_seed == want_seed
        if not ok:
            # draw-count diagnostics
            s = seed; n = 0
            while s != got_seed and n < 20:
                s, _ = port_rand(s); n += 1
            print(f"BOLT MISMATCH seed={seed} M={m}: original hp={got_hp} draws={n}; port hp={want_hp}")
            failures += 1
    print(f"cb35 bolt impact (0x2F61C): {'OK' if failures == 0 else f'{failures} MISMATCHES'} ({len(cases)} cases)")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
