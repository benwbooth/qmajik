#!/usr/bin/env python3
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle_melee_check import run_case, port_rand, STUBS, ATT, DEF, ATT_BODY, DEF_BODY, SEED_FLAT
from emu_oracle import Oracle

seed = 77
orc = Oracle()
for seg, off in STUBS:
    orc.stub_far(seg, off, lambda o: None)
for base in (ATT, DEF, ATT_BODY, DEF_BODY):
    orc.zero(base, 0x80)
orc.w16(ATT + 0x14, ATT_BODY & 0xF); orc.w16(ATT + 0x16, ATT_BODY >> 4)
orc.w16(DEF + 0x14, DEF_BODY & 0xF); orc.w16(DEF + 0x16, DEF_BODY >> 4)
orc.w8(ATT_BODY + 0xc, 50)
orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
orc.w16(SEED_FLAT, seed & 0xFFFF); orc.w16(SEED_FLAT + 2, seed >> 16)
ax, _ = orc.call_far(0x3506D, [ATT & 0xF, ATT >> 4, DEF & 0xF, DEF >> 4])
end_seed = orc.r16(SEED_FLAT) | (orc.r16(SEED_FLAT + 2) << 16)
# count steps
s = seed; steps = 0; rolls = []
while s != end_seed and steps < 10:
    s, raw = port_rand(s)
    rolls.append(raw)
    steps += 1
print(f"ax={ax} draws={steps} raws={rolls}")
print("as one_to(100):", [r % 100 + 1 for r in rolls])
