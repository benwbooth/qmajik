#!/usr/bin/env python3
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
ACT = 0x62000; BODY = 0x62800
orc = Oracle()
orc.zero(ACT, 0x80); orc.zero(BODY, 0x80)
orc.w16(ACT + 0x14, BODY & 0xF); orc.w16(ACT + 0x16, BODY >> 4)
orc.w8(BODY + 0xc, 50)
for code, base in ((0x408, 1), (0x408, 2), (0x408, 3), (0x408, 4), (0x408, 0xFFFF), (0x408, 0xFFFD)):
    ax, _ = orc.call_far(0x2DFF6, [ACT & 0xF, ACT >> 4, code, base])
    print(f"score(code={code:#x}, base={base}) = {ax}")
