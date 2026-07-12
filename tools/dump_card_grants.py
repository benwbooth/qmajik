#!/usr/bin/env python3
"""Dump the item card-grant tables (the cursed/blessed-items decode).

- Card ROWS at 40ae:0x676 (10 bytes: card_id|0x8000-use-rolled-magnitude,
  w2/w4 creator args, w6 fixed magnitude, w8 next-row index — linked).
- Card DESCRIPTORS at segment 0x4ca5, stride 0x21 (+0xb default
  magnitude; +0x0 name ptr like the item descriptor table; the callback
  selector drives cb160 weld / cb120-125 removal gates etc.).

Usage: python3 tools/dump_card_grants.py [row_count]
"""
import struct
import sys

data = open('analysis/disasm/majik/raw/majik_load.bin', 'rb').read()
ROWS = 0x40ae * 16 + 0x676
CARDS = 0x4ca5 * 16
n = int(sys.argv[1]) if len(sys.argv) > 1 else 96


def r16(a):
    return struct.unpack_from('<H', data, a)[0]


def name_at(a):
    out = bytearray()
    while data[a] and len(out) < 40:
        out.append(data[a])
        a += 1
    return out.decode('ascii', 'replace')


print(f'card rows at 40ae:0676 (flat {ROWS:#x}):')
for i in range(n):
    a = ROWS + i * 10
    w0, w2, w4, w6, w8 = (r16(a + k) for k in (0, 2, 4, 6, 8))
    card = w0 & 0x7FFF
    rolled = ' rolled-mag' if w0 & 0x8000 else ''
    c = CARDS + card * 0x21
    nm_ptr = r16(c)
    nm = name_at(0x4ca5 * 16 + nm_ptr) if nm_ptr else '?'
    dflt = r16(c + 0xb)
    cb = r16(c + 0x9)
    print(f'  row {i:3}: card {card:3} ({nm!r} cb? {cb:#06x} dflt {dflt})'
          f' w2={w2:#06x} w4={w4:#06x} mag={w6}{rolled} next={w8}')
