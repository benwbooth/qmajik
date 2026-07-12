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
    # -- E: FULL-STATE lockstep (the post-100% goal: compare state
    # wholesale, not projections — set after the cursed-items gap showed
    # RNG-draw parity can hide dropped state)
    full_state = [
        # tools/objchild_capture.py walks every objslot record's +0x14
        # chain in the booted snapshot (217 children incl. a REAL cursed
        # item: slot 1 carries removal-gate cb121) -> sidecar objchild
        # rows -> seeded into floor_items' child_effects by the CLI.
        ("item/child-effect chains decoded into the state capture", True),
        # mapgen.rs card_grant_children + item_card_grants (DI = clamped
        # level, cited 0xe7d4) attach the picked group's children at live
        # item creation; probe test: cursed items (cb120/121/124/125)
        # exist across a 5-seed sweep. Suite green, draw/mapgen oracles
        # unchanged.
        ("item grant children MATERIALIZED at spawn (cursed items fixed)", True),
        # wear fires the cb160 weld; takeoff blocked by cb160/120/121/
        # 124/125 children ("it's cursed and can't be removed"); scenario
        # test covers wear->weld->blocked-takeoff. The temple UNCURSE
        # service (pay-gold prompt at 0x2a3c6, tests item flags +0x10
        # bit 4) is an undecoded SHOP-subsystem gap -> tracked by axis F.
        ("curse behaviors wired to item children + session scenarios", True),
        # tools/fullstate_capture.py (5 turns x 35 actors + 94 items +
        # ~800 children) vs QMAJIK_FULLSTATE (the port's canonical dump);
        # tools/fullstate_diff.py runs and triages: (x,y,due) CLEAN all
        # turns; queue = capture chain-walk validation (junk triples),
        # blank-node canonicalization (31), registry-slot universe
        # alignment (102 item children) -> E5's work list.
        ("per-turn FULL record-graph differ (actors+items+children)", True),
        # BOTH scripted walks (4-key pgdn + 8-key with blocked moves)
        # are FULL-STATE CLEAN: every actor field, child multiset, and
        # item child across the record graph, all turns
        # (tools/fullstate_diff.py). The road there decoded: jostle wake,
        # actor +0x10 = the target pair, and the flank ladder's
        # ALTERNATING EXPANDING rotations (step-executor probe).
        ("scripted session full-state clean", True),
        # The 100-random-key fuzz session (fuzz_keys 1234, all directions
        # + diagonals) is FULL-STATE EXACT on all 101 captured turns
        # (tools/fullstate_diff.py vs the resumable orig capture; overlap
        # turns 76-91 of the two independent orig runs matched exactly).
        # The road there decoded: per-actor turn costs, the scatter's
        # paired_effect_apply entry gates + the periodic (interval-10)
        # cb104 followup pump event, and the t90 boundary regen order.
        ("fuzzed sessions (100+ random keys) full-state clean", True),
    ]
    # -- F: original-code coverage accounting
    coverage = [
        # QMAJIK_COVERAGE block hooks in emu_boot + emu_oracle;
        # tools/coverage_report.py: boot + 8-key session + full difftest
        # suite union = 5433 blocks, 374/424 census functions executed
        # (analysis/coverage/oracle_suite_blocks.txt).
        ("basic-block coverage of MAJIK.EXE measured across the oracle suite", True),
        # 50 unexecuted census functions, named + spans: parley (0x1364!
        # a whole conversation subsystem), noxious fumes, spell endowment,
        # trap_spring, options menu, spoiled food, famine boxes, ...
        ("dark-region inventory (unexercised subsystems enumerated)", True),
        # 424/424 census functions execute across the union: the
        # scenario_cbcall harness (15 dark dispatch callbacks in-state via
        # the game's own allocator + table entry), scenario_directcall
        # (helpers, UI fns with queued keys, the famine driver with a
        # pinned-seed whole-grid oracle), and the suite/ per-check dumps.
        # The famine scenario caught and fixed three real bugs: per-arm
        # edge rolls (corners twice), populate_tile's literal level args
        # 0x29/0x27 (misread as object kinds), and the room box's TWO-
        # column si skip — grid + 1806-draw stream now byte-exact
        # (famine_region_driver_matches_0ac58_grid_oracle).
        ("coverage-driven scenarios close the top dark regions", True),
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
    print("E. FULL-STATE lockstep (compare state wholesale, not projections)")
    done = sum(1 for _, d in full_state if d)
    bar("full-state milestones", done, len(full_state))
    for name, d in full_state:
        print(f"      [{'x' if d else ' '}] {name}")
    print("F. Original-code coverage accounting")
    done = sum(1 for _, d in coverage if d)
    bar("coverage milestones", done, len(coverage))
    for name, d in coverage:
        print(f"      [{'x' if d else ' '}] {name}")
    weights = (
        len(full) / max(1, game_logic),
        min(1.0, len(oracle_addrs) / max(1, game_logic)),
        sum(1 for _, d in lockstep if d) / len(lockstep),
        sum(1 for _, d in presentation if d) / len(presentation),
        sum(1 for _, d in full_state if d) / len(full_state),
        sum(1 for _, d in coverage if d) / len(coverage),
    )
    overall = sum(weights) / len(weights) * 100
    print(f"OVERALL (equal-weight A-F): {overall:.0f}%   "
          f"({len(descriptors)} difftest descriptors total)")


if __name__ == "__main__":
    main()
