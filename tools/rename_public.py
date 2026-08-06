#!/usr/bin/env python3
"""Rename a public (linker-visible) symbol across source and manifests.

A public rename must stay in step everywhere at once:
  - every C declaration/use in recomp/source/*.c|*.C|*.h
  - the "_name" form in recomp/manifests/*.json (public / target_name)
    and recomp/program.json
The EXE stays byte-identical because TLINK resolves by name; only the
map and OBJ symbol tables change. Verify with tools/verify_exact.sh
afterwards (TLINK has a symbol-table budget: watch for link failures
after many longer names).

    python3 tools/rename_public.py old_name new_name [more pairs...]
    python3 tools/rename_public.py --from-file renames.txt   # "old new" per line
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "recomp" / "source"
MANIFESTS = ROOT / "recomp" / "manifests"

IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def load_pairs(argv):
    pairs = []
    if argv and argv[0] == "--from-file":
        for line in Path(argv[1]).read_text().splitlines():
            line = line.split("#", 1)[0].strip()
            if line:
                old, new = line.split()
                pairs.append((old, new))
    else:
        if len(argv) % 2:
            sys.exit("need old/new pairs")
        pairs = list(zip(argv[0::2], argv[1::2]))
    for old, new in pairs:
        if not IDENT.match(old) or not IDENT.match(new):
            sys.exit(f"bad identifier in pair {old} {new}")
    return pairs


def main():
    argv = sys.argv[1:]
    force = "--force" in argv
    argv = [a for a in argv if a != "--force"]
    pairs = load_pairs(argv)
    targets = sorted(SRC.glob("*.[cChH]")) + sorted(MANIFESTS.glob("*.json"))
    targets.append(ROOT / "recomp" / "program.json")
    news = [n for _, n in pairs]
    # Comments legitimately cite canonical names ahead of the rename, so
    # only code text counts as a collision.
    def code_text(data):
        data = re.sub(rb"/\*.*?\*/", b" ", data, flags=re.S)
        # JSON "meaning" strings are free-text descriptions that often
        # already cite the canonical name; they are not identifiers.
        return re.sub(rb"\"meaning\":\s*\"[^\"]*\"", b" ", data)

    for old, new in pairs:
        hits = []
        alias = re.compile(rb"#define\s+%s\s+%s\b"
                           % (new.encode(), old.encode()))
        for p in targets:
            text = alias.sub(b" ", code_text(p.read_bytes()))
            if (re.search(rb"\b_?%s\b" % new.encode(), text)
                    and re.search(rb"\b_?%s\b" % old.encode(), text)):
                hits.append(p.name)
        if hits and not force:
            sys.exit(f"collision: {old} -> {new}: both appear in {hits[:5]}")
        if hits:
            print(f"note: {old} -> {new} co-occurs in {hits[:5]} (forced)")
    total = {}
    for path in targets:
        data = path.read_bytes()
        out = data
        for old, new in pairs:
            # The manifests carry the OBJ-mangled "_name" form; its
            # leading underscore sits inside \b so it needs its own
            # pattern, replaced first so the bare form cannot eat it.
            out, n1 = re.subn(rb"\b_%s\b" % old.encode(),
                              b"_" + new.encode(), out)
            out, n2 = re.subn(rb"\b%s\b" % old.encode(), new.encode(), out)
            if n1 or n2:
                total[old] = total.get(old, 0) + n1 + n2
        if out != data:
            path.write_bytes(out)
            print(f"updated {path.relative_to(ROOT)}")
    for old, new in pairs:
        print(f"{old} -> {new}: {total.get(old, 0)} occurrences")
        if not total.get(old):
            print(f"  WARNING: {old} not found anywhere")


if __name__ == "__main__":
    main()
