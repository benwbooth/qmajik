#!/usr/bin/env python3
"""Dump the segment 0x4057 direction tables from the MZ load image.

DS 0x4057 maps to file offset 0x4057*0x10 = 0x40570 (same seg*0x10 base as the
code segments). Tables observed in fcn.0001e26a / carried-load movement:
  +0x10 dy (stride 2), +0x24 dx (stride 2), +0x38 next-direction chain (stride 4).
Indexed by a 1-based direction index that chains through +0x38.
"""
import struct
import pathlib

IMG = pathlib.Path(__file__).resolve().parent.parent / "analysis/disasm/majik/raw/majik_load.bin"
data = IMG.read_bytes()
base = 0x4057 * 0x10


def word(off):
    return struct.unpack_from("<H", data, base + off)[0]


def sword(off):
    v = word(off)
    return v - 0x10000 if v >= 0x8000 else v


print(f"image size = 0x{len(data):x}, DS 0x4057 base file off = 0x{base:x}")
print("idx  dx(+0x24)  dy(+0x10)  next(+0x38)")
for idx in range(0, 11):
    dx = sword(0x24 + idx * 2)
    dy = sword(0x10 + idx * 2)
    nxt = word(0x38 + idx * 4)
    print(f"{idx:3d}  {dx:9d}  {dy:9d}  {nxt:11d}")
