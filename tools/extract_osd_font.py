#!/usr/bin/env python3
"""Extract the presentation module's text FONT (the 0x385C1 blitter's
tables, DS 0x5194): mode rows of stride 0x1e at +0x24 remap; 10-byte
glyph entries at [mode*0x1e + glyph*0xa + 0x139] with width +2? ...
Empirically dump entry fields + first bitmaps to map the layout."""
import struct, pathlib
data = pathlib.Path("analysis/disasm/majik/raw/majik_load.bin").read_bytes()
BASE = 0x51940
def far(off):
    o, s = struct.unpack_from('<HH', data, off)
    return s * 16 + o
# blitter reads: [bp-0x8]=word [bx+0x1e] (per-mode?); +0x13b w, +0x13d h,
# +0x13f far bitmap. mode index from [mode+0x24] remap table.
print("mode remap bytes [0x24..0x2c]:", data[BASE+0x24:BASE+0x2c].hex())
for mode in range(3):
    row = BASE + mode * 0x1e
    print(f"mode {mode}: row bytes {data[row:row+0x1e].hex()}")
for g in range(4):
    e = BASE + 0 * 0x1e + g * 0xa
    w = struct.unpack_from('<H', data, e + 0x13b)[0]
    h = struct.unpack_from('<H', data, e + 0x13d)[0]
    bmp = far(e + 0x13f)
    v1e = struct.unpack_from('<H', data, e + 0x1e)[0]
    print(f"glyph {g}: +0x1e={v1e:#x} w={w} h={h} bitmap={bmp:#x}")
    if 0 < bmp < len(data):
        for r in range(min(h, 12)):
            rowb = data[bmp + r]
            print('   ', ''.join('#' if rowb & (0x80 >> b) else '.' for b in range(8)))
