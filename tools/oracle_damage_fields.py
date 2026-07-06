#!/usr/bin/env python3
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle_damage_matrix import run, ATT_BODY, DEF_BODY, STUBS, ATT, DEF, SEED_FLAT
from emu_oracle import Oracle

def run_poke(att_off=None, def_off=None, val=24, attack=30, hp=40):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (ATT, DEF, ATT_BODY, DEF_BODY):
        orc.zero(b, 0x80)
    orc.w16(ATT + 0x14, ATT_BODY & 0xF); orc.w16(ATT + 0x16, ATT_BODY >> 4)
    orc.w16(DEF + 0x14, DEF_BODY & 0xF); orc.w16(DEF + 0x16, DEF_BODY >> 4)
    orc.w8(ATT_BODY + 0xd, attack)
    orc.w16(DEF_BODY + 0x10, hp)
    if att_off is not None:
        orc.w8(ATT_BODY + att_off, val)
    if def_off is not None:
        orc.w8(DEF_BODY + def_off, val)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(SEED_FLAT, 0x1234); orc.w16(SEED_FLAT + 2, 0)
    orc.call_far(0x34693, [ATT & 0xF, ATT >> 4, DEF & 0xF, DEF >> 4])
    return orc.r16(DEF_BODY + 0x10)

print("baseline:", run_poke())
print("-- attacker sweep (value 24, looking for strength bonus) --")
for off in range(0x4, 0x20):
    if off == 0xd: continue
    hp = run_poke(att_off=off)
    if hp != 13:
        print(f"  att body+{off:#x}: hp={hp}")
print("-- def +0x1b value sweep --")
for v in (0, 5, 10, 20, 24, 40, 60):
    hp = run_poke(def_off=0x1b, val=v)
    print(f"  def+0x1b={v}: hp={hp} damage={40-hp}")
