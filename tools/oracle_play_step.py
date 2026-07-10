#!/usr/bin/env python3
"""Scenario oracle harness for play-path orchestrators.

Compares fixed play scenarios on the typed `Game` runtime (via `cargo test`
helpers / documented state vectors) and, when Unicorn stubs are available,
against original entry points.

This is the accuracy gate for orchestrators (move / bump / melee / poison tick).
Leaf formula difftest stays in tools/difftest.py.

Scenarios (first batch):
  - open_move: player steps onto empty floor
  - wall_bump: player steps into wall
  - bump_melee: player bumps adjacent creature
  - poison_tick: N world ticks with poison child on player

Run:
  nix-shell -p 'python3.withPackages(ps: [ps.unicorn])' --run \\
    'python3 tools/oracle_play_step.py'
  # or without unicorn (Game-side self-check only):
  python3 tools/oracle_play_step.py --game-only
"""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

SCENARIOS = (
    "open_move",
    "wall_bump",
    "bump_melee",
    "poison_tick",
)


def run_game_scenario_tests() -> int:
    """Drive the Rust Game integration tests that encode the scenario vectors."""
    filters = [
        "tile_enterable_respects_walls_and_occupancy",
        "bump_attack_eventually_slays_adjacent_creature",
        "player_step_open_floor_moves_actor",
        "light_scroll_attaches_illumination_aura",
        "poison_tick_damage_matches_formula",
        "melee_uses_wielded_weapon_attack_bonus",
        "line_of_sight_uses_dos_path",
        "occupied_destination_gate_on_non_player_move",
    ]
    # cargo test accepts one filter; run each and aggregate.
    failed = 0
    for name in filters:
        cmd = [
            "nix",
            "develop",
            "-c",
            "cargo",
            "test",
            "--lib",
            name,
            "--",
            "--nocapture",
        ]
        print(f"== Game scenario: {name} ==")
        proc = subprocess.run(cmd, cwd=ROOT)
        if proc.returncode != 0:
            failed += 1
            print(f"FAIL {name}")
        else:
            print(f"OK   {name}")
    return failed


def original_stub_smoke() -> dict:
    """Optional Unicorn smoke: load image and stub platform far calls."""
    try:
        from emu_oracle import Oracle
    except Exception as exc:  # pragma: no cover
        return {"available": False, "reason": str(exc)}

    orc = Oracle()
    # Common BGI/print/sound stubs used by movement/combat oracles.
    stubs = [
        (0x3625, 0x1249),
        (0x1BBC, 0x1498),
        (0x1BBC, 0x14CA),
        (0x074E, 0x030B),
        (0x074E, 0x061E),
        (0x3FDE, 0x000F),
        (0x3874, 0x000A),
    ]
    for seg, off in stubs:
        orc.stub_far(seg, off, lambda o: None)

    # Poison formula leaf (0x247b2) as a sanity check the oracle path works.
    # Args/layout vary; we only confirm the emulator starts.
    return {
        "available": True,
        "image_bytes": len(orc.image),
        "stubs": len(stubs),
        "scenarios": list(SCENARIOS),
        "note": (
            "Full original vs Game state-vector diffs land per-scenario as "
            "movement/combat stubs mature; Game tests are the current gate."
        ),
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument(
        "--game-only",
        action="store_true",
        help="Skip Unicorn smoke; run Game scenario tests only",
    )
    ap.add_argument(
        "--smoke-only",
        action="store_true",
        help="Only print Unicorn smoke JSON (no cargo tests)",
    )
    args = ap.parse_args()

    smoke = {"available": False, "reason": "skipped"}
    if not args.game_only:
        smoke = original_stub_smoke()
        print(json.dumps({"unicorn_smoke": smoke}, indent=2))

    if args.smoke_only:
        return 0 if smoke.get("available") else 1

    failed = run_game_scenario_tests()
    print(json.dumps({"game_scenario_failures": failed, "scenarios": list(SCENARIOS)}))
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
