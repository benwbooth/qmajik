#!/usr/bin/env python3
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

VIC = 0x62000; VIC_BODY = 0x62800; SKILL = 0x63100
STUBS = [
    (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
]
for mag, body9 in ((0, 0), (11, 0), (14, 0), (20, 0), (0, 14), (0, 20)):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (VIC, VIC_BODY, SKILL):
        orc.zero(b, 0x80)
    orc.w16(VIC + 0x14, VIC_BODY & 0xF); orc.w16(VIC + 0x16, VIC_BODY >> 4)
    orc.w8(VIC_BODY + 0x9, body9)
    if mag:
        orc.w16(VIC + 0x8, SKILL & 0xF); orc.w16(VIC + 0xa, SKILL >> 4)
        orc.w16(SKILL + 0xe, 0x41b)
        orc.w16(SKILL + 0x12, mag)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    ax, _ = orc.call_far(0x22989, [VIC & 0xF, VIC >> 4])
    print(f"child_mag={mag} body+0x9={body9}: resist_helper ax={ax}")
