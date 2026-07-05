#!/usr/bin/env python3
"""Dump and profile the item/creature descriptor table from the MZ load image.

Access path (decoded from fcn.00014e65 (26b5) / fcn.0001704a (489a)):
  T1   = 40ae:4187                              # 10-entry far-pointer table (item groups)
  rec2 = *(far)T1[i]  + k*0x0b                  # stride-11 sub-category records
         rec2 layout: +0 byte, +1 farptr, +5 farptr->T2, +9 word = record count
  T2   = *(far)(rec2+5)                         # stride-33 record array
  rec3 = T2 + j*0x21                            # stride-33 item/creature descriptor

Ph5 status: field SEMANTICS below are DATA-CONFIRMED across 1087 live records
(names dereferenced from +0x00 read as real item names, e.g. "corpse",
"blue fungus"). Only the fine meaning of a few stat/flag bytes stays inferred.

stride-33 descriptor field map (data-confirmed):
  +0x00..+0x03  far pointer -> item NAME string ('.'-separated name list) [CONFIRMED]
  +0x04         item type/class enum (0..200, ~16 values)
  +0x06/08/0a/0c small stat/param bytes (0..10)
  +0x0e         percentage-like value (0..100)
  +0x10         value/cost (0..250)
  +0x11         level/index (0..19)
  +0x12         quantity/scale (1..250)
  +0x13         value (0..250)
  +0x14         percentage-like value (0..100)
  +0x15..+0x18  optional far pointer -> sub-record/table (null or 40ae:*)
  +0x19..+0x1c  optional far pointer -> sub-record/table
  +0x1d/+0x1e   category BITMASK word (powers of two; & 0x3ff iterated in 26b5)
  +0x1f         small enum (0..5)
  +0x20         bitmask byte (powers of two)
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


def name_at(seg, off):
    tgt = flat(seg, off)
    if not (0 <= tgt < len(data)):
        return "<OOR>"
    end = data.find(b"\x00", tgt, tgt + 64)
    raw = data[tgt : (end if end != -1 else tgt + 64)]
    return raw.decode("latin-1", "replace")


T1BASE = flat(0x40AE, 0x4187)

records = []
for i in range(10):
    fp = farptr(T1BASE + i * 4)
    if fp is None:
        break
    T1i = flat(*fp)
    for k in range(32):
        rec2 = T1i + k * 0x0B
        if rec2 + 0x0B > len(data):
            break
        b = data[rec2 : rec2 + 0x0B]
        if b == b"\x00" * 0x0B:
            continue
        fp2 = farptr(rec2 + 5)
        cnt = struct.unpack_from("<H", data, rec2 + 9)[0]
        if fp2 is None or not (0 < cnt <= 64):
            continue
        T2 = flat(*fp2)
        for j in range(cnt):
            r3 = T2 + j * 0x21
            if r3 + 0x21 <= len(data):
                records.append((i, k, j, data[r3 : r3 + 0x21]))


def main():
    print(f"descriptor pointer table 40ae:4187 -> 10 item-group entries")
    print(f"total stride-33 descriptor records: {len(records)}\n")

    # 26b5 loadout-category slot table.
    print("26b5 loadout-category slot table (4a14:003a):")
    slot_base = flat(0x4A14, 0x3A)
    for bit in range(10):
        a, b = struct.unpack_from("<HH", data, slot_base + bit * 4)
        print(f"  bit {bit}: slot_off={a} chain={b}")

    # Sample records with their names.
    print("\nsample descriptors (group,sub,idx  name  type+04  qty+12  mask+1d):")
    for (i, k, j, r) in records[:16]:
        o, s = struct.unpack_from("<HH", r, 0)
        nm = name_at(s, o).split(".")[0]
        typ = r[0x04]
        qty = r[0x12]
        mask = struct.unpack_from("<H", r, 0x1D)[0]
        print(f"  ({i},{k},{j})  {nm:<22.22}  t={typ:3d}  q={qty:3d}  mask={mask:#06x}")


if __name__ == "__main__":
    main()
