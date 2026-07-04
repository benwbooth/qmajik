#!/usr/bin/env python3
"""Decompilation progress meter for the qmajik port.

Denominator: r2 seed functions in analysis/disasm/majik/r2/functions.tsv.
Numerator: seed functions whose flat address is referenced as translated in
docs/decompilation-map.md (either as a bare flat offset like `14003`/`0x14003`
or as a seg:off pair like `127b:1853`, converted flat = seg*16+off).
"""
import re
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
TSV = ROOT / "analysis/disasm/majik/r2/functions.tsv"
MAP = ROOT / "docs/decompilation-map.md"

# Seed function flat addresses.
seeds = set()
for line in TSV.read_text().splitlines():
    m = re.match(r"\s*0x([0-9a-fA-F]+)\s+\d+\s+", line)
    if m:
        seeds.add(int(m.group(1), 16))

text = MAP.read_text()

# Collect flat addresses referenced in the map.
refs = set()
# seg:off pairs -> flat
for seg, off in re.findall(r"\b([0-9a-fA-F]{3,4}):([0-9a-fA-F]{3,4})\b", text):
    refs.add(int(seg, 16) * 16 + int(off, 16))
# bare flat offsets (4-6 hex digits), with or without 0x
for tok in re.findall(r"(?<![0-9a-fA-Fx:])0x([0-9a-fA-F]{4,6})\b", text):
    refs.add(int(tok, 16))
for tok in re.findall(r"(?<![0-9a-fA-Fx:.])`([0-9a-fA-F]{4,6})`", text):
    refs.add(int(tok, 16))

covered = seeds & refs
pct = 100.0 * len(covered) / len(seeds) if seeds else 0.0
print(f"seeds={len(seeds)} covered={len(covered)} pct={pct:.1f}%")
