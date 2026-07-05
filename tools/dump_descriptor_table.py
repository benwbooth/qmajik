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


# 26b5 slot table: DS 4a14 offset 0x3a, records {+0x3a slot_off, +0x3c chain} stride 4.
slot_base = flat(0x4A14, 0x3A)
print("26b5 loadout-category slot table (4a14:003a):")
print("bit  slot_off  chain")
for i in range(0, 10):
    a, b = struct.unpack_from("<HH", data, slot_base + i * 4)
    print(f"{i:3d}  {a:6d}    {b}")
print()

# Dump the first stride-33 descriptor record via the full access path
# 40ae:4187[0] -> +0*0x0b -> *(+5) -> +0*0x21.
t1 = farptr(flat(0x40AE, 0x4187))
if t1:
    T1 = flat(t1[0], t1[1])
    rec2 = T1 + 0 * 0x0B
    t2 = farptr(rec2 + 5)
    if t2:
        rec3 = flat(t2[0], t2[1]) + 0 * 0x21
        rec = data[rec3 : rec3 + 0x21]
        print(f"first stride-33 descriptor record at file 0x{rec3:05x}:")
        print("  " + " ".join(f"{b:02x}" for b in rec))
        print()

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
