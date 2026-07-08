#!/usr/bin/env python3
"""Function census for MAJIK.EXE — the address->status foundation.

Builds a machine-readable inventory of every function entry point in the
original binary and cross-references it against the Rust port, so the exact
set of un-ported / un-verified game-logic functions is countable.

Sources of function entries:
  1. FAR call targets  (`9A off seg`  →  flat = seg*16 + off) — exact, and the
     primary cross-module signal in Borland large-model code.
  2. NEAR call targets  (`E8 rel16`) — intra-segment; ndisasm pre-resolves them.
  3. Standard prologues (`55 8B EC`, push bp / mov bp,sp) — catches uncalled or
     indirectly-called functions.

For each entry we record:
  - in-degree (how many call sites target it) — the priority signal; a function
    called from 40 sites is core, one called once is likely trivial.
  - whether the Rust source cites an address that falls inside its body
    (`cited`) — the de-facto "ported / understood" marker.
  - a coarse class (data / low-runtime / game / high-region) by address band.

Outputs docs/function-census.csv (machine-readable) and prints a summary.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASM = os.path.join(ROOT, "analysis/disasm/majik/raw/majik.ndisasm.asm")
BIN = os.path.join(ROOT, "analysis/disasm/majik/raw/majik_load.bin")
SRC = os.path.join(ROOT, "src")
OUT_CSV = os.path.join(ROOT, "docs/function-census.csv")
OUT_MD = os.path.join(ROOT, "docs/function-census.md")

# The message/string region begins here (per docs) — code below, data above.
DATA_REGION_START = 0x44000

LINE_RE = re.compile(r"^([0-9A-Fa-f]{8})  (\S+)\s+(.*)$")
FAR_CALL_RE = re.compile(r"call word 0x([0-9a-f]+):word 0x([0-9a-f]+)")
NEAR_CALL_RE = re.compile(r"^call 0x([0-9a-f]+)$")

# The game's DATA segments (globals the game logic reads/writes). Borland CRT
# and the BGI graphics library never load these — so a function that does is
# game logic, not library boilerplate.
GAME_DATA_SEGMENTS = (
    0x4057,  # main globals (player/viewport/current colour/aux grid)
    0x40AC,  # actor/object/effect record-chain head vectors
    0x40AE,  # definition tables (item/monster/effect descriptors)
    0x513B,  # the record allocator free-list
    0x5194,  # render/tile geometry globals
    0x5340,  # the RNG seed
    0x21B3,  # the record factory / effect appliers
)
SEG_CONST_RE = re.compile(r"0x([0-9a-f]{4})\b")


def parse_disasm():
    """Return (entries, indeg, ops_by_addr).

    entries: set of flat function-entry addresses.
    indeg:   {flat: call-site count}.
    ops_by_addr: {flat: operand-text} for every instruction (body scanning).
    """
    entries = set()
    indeg = {}
    ops_by_addr = {}
    prev_addr = None
    prev_bytes = None
    with open(ASM, "r", errors="replace") as fh:
        for line in fh:
            m = LINE_RE.match(line)
            if not m:
                continue
            addr = int(m.group(1), 16)
            raw = m.group(2)
            operands = m.group(3).strip()
            ops_by_addr[addr] = operands

            # Prologue: push bp (0x55) followed by mov bp,sp (0x8bec). ndisasm
            # splits these across lines, so detect 0x55 then 0x8bec next.
            if prev_bytes == "55" and raw.lower() == "8bec":
                entries.add(prev_addr)

            fm = FAR_CALL_RE.search(operands)
            if fm:
                seg = int(fm.group(1), 16)
                off = int(fm.group(2), 16)
                tgt = seg * 16 + off
                entries.add(tgt)
                indeg[tgt] = indeg.get(tgt, 0) + 1
            else:
                nm = NEAR_CALL_RE.match(operands)
                if nm:
                    tgt = int(nm.group(1), 16)
                    entries.add(tgt)
                    indeg[tgt] = indeg.get(tgt, 0) + 1

            prev_addr = addr
            prev_bytes = raw
    return entries, indeg, ops_by_addr


def cited_flats(root, exts):
    """Every flat address cited under `root` (files with one of `exts`), from
    the `seg:off`, `seg:0xoff`, and `0xFLAT` citation forms. Sorted list."""
    flats = set()
    text = []
    for base, _dirs, files in os.walk(root):
        for f in files:
            if any(f.endswith(e) for e in exts):
                with open(os.path.join(base, f), "r", errors="replace") as fh:
                    text.append(fh.read())
    blob = "\n".join(text)

    # seg:off  (4 hex : 4 hex) — e.g. `45d5:353a`.
    for seg, off in re.findall(r"\b([0-9a-fA-F]{4}):([0-9a-fA-F]{4})\b", blob):
        flats.add(int(seg, 16) * 16 + int(off, 16))
    # seg:0xoff  (4 hex : 0x + hex) — e.g. `5194:0x1e`, `4057:0x0a`.
    for seg, off in re.findall(r"\b([0-9a-fA-F]{4}):0x([0-9a-fA-F]{1,4})\b", blob):
        flats.add(int(seg, 16) * 16 + int(off, 16))
    # 0xFLAT  (4-5 hex flat addresses in the code range).
    for hexv in re.findall(r"0x([0-9A-Fa-f]{4,5})\b", blob):
        v = int(hexv, 16)
        if 0x1000 <= v < 0x53000:
            flats.add(v)
    # bare 5-hex flat  (the docs' mapgen style: `09e77`, `095ab`, `097c6`) —
    # 5 digits is distinctive enough to avoid most false positives.
    for hexv in re.findall(r"\b([0-9a-f]{5})\b", blob):
        v = int(hexv, 16)
        if 0x1000 <= v < 0x53000:
            flats.add(v)
    return sorted(flats)


def touches_game_data(body_ops):
    """True if the function body loads any game DATA segment constant — the
    marker that separates game logic from Borland CRT / BGI library code."""
    for ops in body_ops:
        for hx in SEG_CONST_RE.findall(ops):
            if int(hx, 16) in GAME_DATA_SEGMENTS:
                return True
    return False


def main():
    if not os.path.exists(ASM):
        print(f"missing {ASM}", file=sys.stderr)
        return 2
    entries, indeg, ops_by_addr = parse_disasm()
    code_set = set(ops_by_addr.keys())
    funcs = sorted(a for a in entries if a in code_set and a < 0x53000)
    addr_order = sorted(ops_by_addr.keys())

    # Body extent: entry -> next entry.
    nexts = {}
    for i, a in enumerate(funcs):
        nexts[a] = funcs[i + 1] if i + 1 < len(funcs) else 0x53000

    # Pre-bucket instruction addresses so body scans are O(n) not O(n*m).
    import bisect

    def body_ops(a, hi):
        lo_i = bisect.bisect_left(addr_order, a)
        hi_i = bisect.bisect_left(addr_order, hi)
        return [ops_by_addr[addr_order[i]] for i in range(lo_i, hi_i)]

    # Three citation sources → three states.
    ported = sorted(cited_flats(SRC, (".rs",)))
    documented = sorted(cited_flats(os.path.join(ROOT, "docs"), (".md",)))
    oracle = sorted(cited_flats(os.path.join(ROOT, "tools"), (".py",)))

    def hit(sorted_flats, a, hi):
        i = bisect.bisect_left(sorted_flats, a)
        return i < len(sorted_flats) and sorted_flats[i] < hi

    rows = []
    for a in funcs:
        hi = nexts[a]
        bo = body_ops(a, hi)
        if a >= DATA_REGION_START:
            cls = "data-region"
        elif touches_game_data(bo):
            cls = "game"
        else:
            cls = "library"
        rows.append(
            {
                "flat": a,
                "indeg": indeg.get(a, 0),
                "class": cls,
                "size": hi - a,
                "ported": hit(ported, a, hi),
                "documented": hit(documented, a, hi),
                "oracle": hit(oracle, a, hi),
            }
        )

    os.makedirs(os.path.dirname(OUT_CSV), exist_ok=True)
    with open(OUT_CSV, "w") as fh:
        fh.write("flat_hex,seg_off,in_degree,size,class,ported,documented,oracle,status\n")
        for r in rows:
            a = r["flat"]
            seg = (a >> 4) & 0xF000
            status = (
                "ported"
                if r["ported"]
                else "documented"
                if r["documented"]
                else "oracle-only"
                if r["oracle"]
                else "gap"
            )
            fh.write(
                f"0x{a:05x},{seg:04x}:{a-seg*16:04x},{r['indeg']},{r['size']},{r['class']},"
                f"{int(r['ported'])},{int(r['documented'])},{int(r['oracle'])},{status}\n"
            )

    game = [r for r in rows if r["class"] == "game"]
    g_ported = [r for r in game if r["ported"]]
    g_doc_only = [r for r in game if not r["ported"] and r["documented"]]
    g_oracle_only = [r for r in game if not r["ported"] and not r["documented"] and r["oracle"]]
    g_gap = [r for r in game if not (r["ported"] or r["documented"] or r["oracle"])]
    lib = [r for r in rows if r["class"] == "library"]
    print(f"total function entries:          {len(rows)}")
    print(f"  library (CRT/BGI, skip):       {len(lib)}")
    print(f"  GAME-LOGIC functions:          {len(game)}")
    print(f"    ported (cited in src):       {len(g_ported)}")
    print(f"    RE'd only (docs, not ported):{len(g_doc_only)}")
    print(f"    oracle-only (tested, no port/doc): {len(g_oracle_only)}")
    print(f"    GAP (no port/doc/oracle):    {len(g_gap)}")
    understood = len(g_ported) + len(g_doc_only) + len(g_oracle_only)
    print(f"  game-logic PORTED coverage:    {100*len(g_ported)/max(1,len(game)):.1f}%")
    print(f"  game-logic UNDERSTOOD coverage:{100*understood/max(1,len(game)):.1f}%")
    print()
    print("Top 30 GAP game-logic functions by in-degree (no port/doc/oracle):")
    for r in sorted(g_gap, key=lambda r: -r["indeg"])[:30]:
        a = r["flat"]
        seg = (a >> 4) & 0xF000
        print(
            f"  0x{a:05x}  ({seg:04x}:{a-seg*16:04x})  "
            f"called {r['indeg']:>3}x  {r['size']:>4}B"
        )
    print()
    print(f"wrote {OUT_CSV}")

    # Markdown report (regenerated with the CSV; keep them in sync).
    understood = len(g_ported) + len(g_doc_only) + len(g_oracle_only)
    top_gaps = sorted(g_gap, key=lambda r: -r["indeg"])[:40]
    top_doc_only = sorted(g_doc_only, key=lambda r: -r["indeg"])[:25]
    with open(OUT_MD, "w") as fh:
        fh.write("# Function census — MAJIK.EXE ↔ Rust port\n\n")
        fh.write(
            "Regenerate with `python3 tools/function_census.py`. Machine-readable\n"
            "detail (every entry) is in `function-census.csv`.\n\n"
        )
        fh.write("## Method\n\n")
        fh.write(
            "- **Function entries** = union of every CALL target (far calls carry a\n"
            "  full `seg:off`; near calls are ndisasm-resolved) and every standard\n"
            "  `push bp;mov bp,sp` prologue.\n"
            "- **Class**: a function is **game-logic** if its body loads a game DATA\n"
            "  segment (`0x4057/40ac/40ae/513b/5194/5340/21b3`); otherwise it's\n"
            "  **library** (Borland CRT / BGI) and out of scope.\n"
            "- **Status** cross-references citations of the function's address:\n"
            "  **ported** (cited in `src/`), **RE'd** (cited in `docs/`),\n"
            "  **oracle-tested** (cited in `tools/`), else **gap**.\n"
            "- **Caveat**: status is a *citation proxy*. A function ported without\n"
            "  citing its raw address (e.g. the RNG) reads as a gap — so PORTED is an\n"
            "  under-count, and the gap list is where to look, not gospel.\n\n"
        )
        fh.write("## Snapshot\n\n")
        fh.write("| bucket | count |\n|---|---|\n")
        fh.write(f"| total function entries | {len(rows)} |\n")
        fh.write(f"| library (CRT/BGI, skip) | {len(lib)} |\n")
        fh.write(f"| **game-logic functions** | **{len(game)}** |\n")
        fh.write(f"| — ported (in src) | {len(g_ported)} |\n")
        fh.write(f"| — RE'd only (docs, not ported) | {len(g_doc_only)} |\n")
        fh.write(f"| — oracle-only | {len(g_oracle_only)} |\n")
        fh.write(f"| — **gap** (no port/doc/oracle) | **{len(g_gap)}** |\n\n")
        fh.write(
            f"**Game-logic ported: {100*len(g_ported)/max(1,len(game)):.1f}%** · "
            f"**understood: {100*understood/max(1,len(game)):.1f}%**\n\n"
        )
        fh.write(
            "The ported→understood gap is the **wiring/translation backlog**: "
            "functions RE'd (or oracle-tested) but not yet a called Rust function.\n\n"
        )
        fh.write("## Gap functions by call frequency (verify/port first)\n\n")
        fh.write("| flat | seg:off | called | size |\n|---|---|---|---|\n")
        for r in top_gaps:
            a = r["flat"]
            seg = (a >> 4) & 0xF000
            fh.write(f"| 0x{a:05x} | {seg:04x}:{a-seg*16:04x} | {r['indeg']} | {r['size']}B |\n")
        fh.write("\n## RE'd-but-not-ported by call frequency (wire these)\n\n")
        fh.write("| flat | seg:off | called | size |\n|---|---|---|---|\n")
        for r in top_doc_only:
            a = r["flat"]
            seg = (a >> 4) & 0xF000
            fh.write(f"| 0x{a:05x} | {seg:04x}:{a-seg*16:04x} | {r['indeg']} | {r['size']}B |\n")
    print(f"wrote {OUT_MD}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
