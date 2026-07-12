#!/usr/bin/env python3
"""The honest progress dashboard — run after every work cycle.

100% is defined as ALL of:
  A. Every reachable game-logic function has a full typed port (CSV full).
  B. Every portable leaf/formula is BINARY-verified (difftest that executes
     the original in Unicorn — model tests count separately, they are not
     verification).
  C. The orchestrators (movement/melee/turn/cast/mapgen) pass LOCKSTEP
     scenario diffs against the booted original (per-turn state vector).
  D. Presentation: frame/blit-placement oracle passes; audio event stream
     matches the recorded original stream.

Run: python3 tools/progress_report.py
"""
import csv
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def bar(label, num, den, note=""):
    pct = 100 * num // max(1, den)
    filled = pct * 30 // 100
    print(f"  {label:<34} [{'#' * filled}{'.' * (30 - filled)}] "
          f"{num}/{den} = {pct}%  {note}")


def main():
    # -- A: typed port depth from parity-symbols.csv
    rows = list(csv.DictReader(open(os.path.join(ROOT, "docs/parity-symbols.csv"))))
    full = [r for r in rows if r["port_depth"] == "full"]
    extract = [r for r in rows if r["port_depth"] == "extract"]
    platform = [r for r in rows if r["port_depth"] == "platform"]
    game_logic = len(rows) - len(platform)

    # -- B: difftest descriptors, oracle vs model, distinct flat addresses
    src = open(os.path.join(ROOT, "tools/difftest.py")).read()
    body = src[src.index("DESCRIPTORS = ["):]
    descriptors = re.findall(r'\{\s*\n\s*"name": "([^"]+)".*?\n    \},', body, re.S)
    oracle_addrs, model_addrs = set(), set()
    for block_match in re.finditer(r'\{(\s*\n\s*"name": "([^"]+)".*?)\n    \},', body, re.S):
        block, name = block_match.group(1), block_match.group(2)
        addrs = set(re.findall(r"0x[0-9a-fA-F]{4,5}", name))
        if '"model": True' in block:
            model_addrs |= addrs
        else:
            oracle_addrs |= addrs
    model_addrs -= oracle_addrs

    # -- C: lockstep milestones (flip to True as they land)
    lockstep = [
        ("boot original to in-game under Unicorn", True),
        ("mapgen grid adjudicated vs real init", True),
        ("mapgen grid MATCHES real init (0 diff cells)", True),
        ("per-turn state-vector differ running", True),
        ("turn-1 creature sweep draw-exact (136/136)", True),
        ("4-move walk: FULL state-exact (pos+rng+35 actors, 5/5 turns)", True),
        ("movement/melee scenarios lockstep-clean", True),
        ("full scripted session lockstep-clean", True),
    ]
    # -- D: presentation milestones
    presentation = [
        ("asset decode vs .TIF oracles", True),
        ("map objects blit as sprites (not text)", True),
        # tools/drawlog_diff.py: the port's draw-event stream (place/vacate
        # 0xb478/0xbfcb, FOV reveal rays 0x20357, scroll repaint 0x570a/
        # 0x59e6) is EXACT vs the booted original over an 8-key script
        # (132 draws: kind/cell/glyph/order), suite green.
        ("blit-placement oracle vs booted original", True),
        # tools/vga_frame.py (write-mode-2 plane model over Unicorn) vs
        # the port's render_display_frame (QMAJIK_RENDER_DISP): the full
        # 25x16-cell viewport is PIXEL-EXACT (400/400 cells) at boot AND
        # after the 4-key walk (tools/frame_diff.py) — caught the wrong
        # sprite sheet (VGAPIC ships; the EGAPIC fallback was 16px tall).
        ("frame pixel-diff vs booted original", True),
        # tools/audiolog_diff.py: the port's 21 sound-selector models vs
        # the REAL dispatch 0x3625:0x1249 called per selector under the
        # audio stubs — all 21 event-exact (alt/noise/tone/delay/silence
        # structure; random tone runs bounds-checked), suite green.
        ("audio event stream diff vs original", True),
    ]

    print("QMAJIK FAITHFUL-PORT PROGRESS (honest: verified means vs the binary)")
    print("A. Typed port coverage")
    bar("full typed ports", len(full), game_logic,
        f"(+{len(extract)} extract = started, not done)")
    print("B. Binary verification (leaves/formulas)")
    bar("fns with ORACLE difftest", len(oracle_addrs), game_logic,
        f"(+{len(model_addrs)} model-only fns = NOT verification)")
    print("C. Lockstep (orchestrators/whole-game)")
    done = sum(1 for _, d in lockstep if d)
    bar("lockstep milestones", done, len(lockstep))
    for name, d in lockstep:
        print(f"      [{'x' if d else ' '}] {name}")
    print("D. Presentation/audio")
    done = sum(1 for _, d in presentation if d)
    bar("presentation milestones", done, len(presentation))
    for name, d in presentation:
        print(f"      [{'x' if d else ' '}] {name}")
    weights = (
        len(full) / max(1, game_logic),
        len(oracle_addrs) / max(1, game_logic),
        sum(1 for _, d in lockstep if d) / len(lockstep),
        sum(1 for _, d in presentation if d) / len(presentation),
    )
    overall = sum(weights) / len(weights) * 100
    print(f"OVERALL (equal-weight A-D): {overall:.0f}%   "
          f"({len(descriptors)} difftest descriptors total)")


if __name__ == "__main__":
    main()
