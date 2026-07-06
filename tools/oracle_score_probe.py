#!/usr/bin/env python3
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACT = 0x62000; BODY = 0x62800
orc = Oracle()
orc.zero(ACT, 0x80); orc.zero(BODY, 0x80)
orc.w8(BODY + 0xc, 50)
orc.w16(ACT + 0x14, BODY & 0xF); orc.w16(ACT + 0x16, BODY >> 4)
# probe 2bd6:2296 (flat 0x2DFF6) with (actor, code, base?) — try arg shapes
for args in ([ACT & 0xF, ACT >> 4, 0x41c], [ACT & 0xF, ACT >> 4, 0x41e], [ACT & 0xF, ACT >> 4, 0x41d]):
    try:
        ax, dx = orc.call_far(0x2DFF6, args)
        print(f"args={args[2:]}: ax={ax}")
    except Exception as exc:
        print(f"args={args[2:]}: {exc}")
