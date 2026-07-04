#!/usr/bin/env python3
"""Dump the item/creature descriptor table structure from the MZ load image.

Access path decoded from fcn.00014e65 (26b5) / fcn.0001704a (489a):
  T1  = *(far)[40ae:4187 + item.+13 * 4]      # stride-4 pointer table
  rec2 = T1 + item.+12 * 0x0b                  # stride-11 records
  T2  = *(far)[rec2 + 5]                        # far pointer inside rec2
  rec3 = T2 + item.+0f * 0x21                   # stride-33 descriptor records
Only the STRUCTURE (strides / pointer levels) is decoded here; the field
semantics are left for Ph5 emulator validation.
"""
import struct
import pathlib

IMG = pathlib.Path(__file__).resolve().parent.parent / "analysis/disasm/majik/raw/majik_load.bin"
data = IMG.read_bytes()


def flat(seg, off):
    return seg * 0x10 + off


def farptr(off):
    if off + 4 > len(data):
        return None
    o, s = struct.unpack_from("<HH", data, off)
    return (s, o)


base = flat(0x40AE, 0x4187)
print(f"image size = 0x{len(data):x}")
print(f"descriptor pointer table 40ae:4187 -> file 0x{base:x}")
print("idx  seg:off (T1)      T1 file")
for idx in range(0, 12):
    fp = farptr(base + idx * 4)
    if fp is None:
        break
    seg, off = fp
    fo = flat(seg, off)
    inrange = "ok" if 0 <= fo < len(data) else "OOR"
    print(f"{idx:3d}  {seg:04x}:{off:04x}    0x{fo:06x} {inrange}")
