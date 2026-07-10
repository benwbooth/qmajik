# Porting standard

**Semantic typed first. Flat `Mem` / `sub_XXXXX` last resort.**
**Thin extracts are not done.** Accuracy requires full end-to-end typed ports.

## Goal

Every reachable **game-logic** original should have a **named typed Rust port of
the full function body**, verified by unit tests and/or scenario oracle (and
leaf Unicorn difftest via `portrun` where useful). Flat addresses remain in docs
and difftest descriptor titles (`0xXXXXX`) for tracking only — they are not Rust
API names.

DOS / BIOS / BGI stay host stubs (`port_depth=platform`).

## Port depth

| Depth | Meaning | Accuracy-done? |
|-------|---------|----------------|
| `extract` | Typed gate/formula only; parent body incomplete or only in runtime glue | **No** |
| `full` | End-to-end typed port + unit tests and/or scenario oracle | **Yes** |
| `platform` | INT21 / BIOS / BGI — stubbed on host | N/A |

Track depth in [`parity-symbols.csv`](parity-symbols.csv) (`port_depth` column).
[`tools/parity_registry.py`](../tools/parity_registry.py) reports **full / extract /
platform / gap** separately. Wiring inventory (hex in difftest or CSV row) is
necessary but **not** the finish line.

## Do

1. Name the function from [`decompilation-map.md`](decompilation-map.md) (or add
   a name there).
2. Implement the **full body** in the right module (`rng`, `viewport`, `map`,
   `trace`, `combat`, `movement`, `runtime`, …) with typed args/returns — no
   `(off, seg)` pairs and no `seg*16+off` helpers in game logic.
3. Wire the port into the live play path ([`runtime.rs`](../src/game/runtime.rs) /
   [`session.rs`](../src/game/session.rs)) when the original is on that path.
4. Add unit tests for pure logic; for orchestrators, add scenario oracles
   ([`tools/oracle_play_step.py`](../tools/oracle_play_step.py) and kin).
5. Wire [`src/game/portrun.rs`](../src/game/portrun.rs) + a difftest descriptor
   whose **name** includes `0xFLAT` and whose `port_fn` is the semantic name
   (leaves / formulas).
6. Record the mapping in [`parity-symbols.csv`](parity-symbols.csv) with
   `port_depth=full` only when the body is complete and verified.

## Do not

- Add new `sub_*` bodies in `parity.rs` or new `parity: True` Mem descriptors
  except as temporary oracle bridges during migration.
- Grow game APIs that take DOS far pointers or write through a flat byte image
  as the primary state model.
- Treat “410/410 wired” or thin gate extracts as the success metric.
- Mark a large original `full` because a one-line predicate was extracted.

## Verification

| Kind | Method |
|------|--------|
| Pure helpers | Unit tests + optional Unicorn difftest via `portrun` |
| State mutators | Typed unit tests on structs; Mem bridge only if a byte oracle still pays |
| Orchestrators (move / melee / scheduler / cast) | Scenario oracle vs original + Game integration tests |
| Platform / BIOS / BGI | Stub; `port_depth=platform` |

## Mem bridge

[`src/game/parity.rs`](../src/game/parity.rs) may still marshal typed state into
a flat image for Unicorn diffs. Game code must not see segmentation. Existing
Mem ports migrate to typed modules over time; new work does not expand them.
