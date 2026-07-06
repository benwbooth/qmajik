#!/usr/bin/env python3
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import oracle_heal_check as ohc
for off in (0x26, 0x27, 0x28, 0x25, 0x24):
    ohc.FAMILY_OFF = off
    got, _ = ohc.run(1, 10, 3, 40, 60)
    print(f"family at +{off:#x}=3: hp 40 -> {got} ({'HARMED' if got < 40 else 'healed'})")
