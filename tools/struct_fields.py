#!/usr/bin/env python3
"""Inventory struct fields in recomp/source with computed byte offsets.

Turbo C 2.01 huge model, byte alignment (-a- default): char=1, int=2,
long=4, far/huge pointer=4, near pointer=2. Emits JSON lines:
  {file, struct, field, offset, size, placeholder}
so RE'd record layouts (next +0, kind +8, flags +0x10, ...) can be
matched against placeholder names (unused_04, value_10, b0007, ...).
"""
import json
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "recomp" / "source"

BASE_SIZES = {
    "char": 1, "int": 2, "short": 2, "long": 4, "float": 4, "double": 8,
    "void": 0,
}
PLACEHOLDER = re.compile(
    r"^(unused|value|field|word|byte|pad|b|p|w|l)_?[0-9a-f]{2,6}$|"
    r"^(nd[0-9a-z]+_)?(b|p)[0-9]{4}$"
)

FIELD_RE = re.compile(
    r"^\s*(?P<type>(?:unsigned\s+|signed\s+)?(?:struct\s+\w+|\w+))\s+"
    r"(?P<decl>[^;{}]+);\s*$"
)


def parse_file(path):
    text = path.read_text(errors="replace")
    # strip comments
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    results = []
    struct_sizes = {}
    # find struct bodies: struct name { ... };
    for m in re.finditer(r"struct\s+(\w+)\s*\{", text):
        name = m.group(1)
        depth = 1
        i = m.end()
        while depth and i < len(text):
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
            i += 1
        body = text[m.end():i - 1]
        if "{" in body:  # nested struct defs not handled; skip outer
            continue
        offset = 0
        fields = []
        ok = True
        for line in body.split(";"):
            line = line.strip()
            if not line:
                continue
            fm = FIELD_RE.match(line + ";")
            if not fm:
                ok = False
                break
            typ = re.sub(r"\s+", " ", fm.group("type").strip())
            base = typ.replace("unsigned ", "").replace("signed ", "")
            for decl in fm.group("decl").split(","):
                decl = decl.strip()
                ptr = "*" in decl
                near = re.search(r"\bnear\b", decl)
                arr = 1
                for am in re.finditer(r"\[(\w+)\]", decl):
                    try:
                        arr *= int(am.group(1), 0)
                    except ValueError:
                        ok = False
                fname = re.sub(r"\[.*", "", decl)
                fname = fname.replace("far", "").replace("near", "")
                fname = fname.replace("*", "").strip()
                if ptr:
                    size = 2 if near else 4
                elif base.startswith("struct "):
                    size = struct_sizes.get(base.split()[1], None)
                    if size is None:
                        ok = False
                        size = 0
                else:
                    size = BASE_SIZES.get(base, None)
                    if size is None:
                        ok = False
                        size = 0
                fields.append((fname, offset, size * arr))
                offset += size * arr
            if not ok:
                break
        if ok:
            struct_sizes[name] = offset
            for fname, off, size in fields:
                results.append({
                    "file": path.name, "struct": name, "field": fname,
                    "offset": off, "size": size,
                    "placeholder": bool(PLACEHOLDER.match(fname)),
                })
    return results


def main():
    only_placeholder = "--all" not in sys.argv
    out = []
    for path in sorted(SRC.glob("*.[cC]")):
        out.extend(parse_file(path))
    for row in out:
        if only_placeholder and not row["placeholder"]:
            continue
        print(json.dumps(row))


if __name__ == "__main__":
    main()
