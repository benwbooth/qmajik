# The 100% port campaign

Goal: every game-logic function in MAJIK.EXE ported to Rust and **verified**
against the original by differential fuzzing. Two tools make this a countable,
machine-checked grind rather than a vibe:

- **`tools/function_census.py`** → `docs/function-census.{csv,md}`: the *what*.
  459 game-logic functions; each tagged ported / RE'd / oracle / gap, ranked by
  call frequency.
- **`tools/difftest.py`** + **`src/game/portrun.rs`**: the *verify*. Runs the
  REAL port and the original (in Unicorn) on identical fuzzed inputs and diffs
  return value + side effects automatically.

## The one honest caveat that shapes the work

The port is an **idiomatic re-decomposition**, not a 1:1 transliteration. Its
function boundaries do not always match the original's:

- Some port helpers (e.g. `attack_turn_delay_base_divisor`) are **inlined** in
  the original — no standalone address to diff; they're covered transitively
  when the enclosing original function is diffed.
- Some original functions read/write the giant DOS data segment; the port uses
  typed structs. Diffing these needs a **per-function adapter**: seed the
  emulator's memory to a random state, run the original, build the *equivalent*
  typed input, run the port, compare the fields the function touches.

So "verify every function" means: **for each ORIGINAL game-logic function, drive
the port through the same computation and diff.** Pure/leaf functions are a
5-minute descriptor; stateful ones are a 30–60-minute adapter (the emulator
setup is the work — the 82 existing `oracle_*.py` scripts already encode much of
it and are harvested into descriptors).

## Process to verify one function

1. Pick the next target from `function-census.md` (highest in-degree first).
2. Add a `portrun.rs` dispatch arm exposing the port's computation as
   `name(u64 args) -> Vec<u64>`.
3. Add a `difftest.py` descriptor: input generator, emulator setup + original
   call + output read, and the port arg vector. Reuse any matching `oracle_*.py`
   memory setup.
4. Run `difftest.py`. Green → mark verified. Red → fix the port (or the RE) until
   the counterexamples vanish.
5. Commit; update the tally below.

## Run

```
nix develop -c cargo build --no-default-features --release
nix-shell -p 'python3.withPackages(ps: [ps.unicorn])' --run 'python3 tools/difftest.py'
```

## Verified tally (differential-fuzzed, return + side effects)

| function | original | status |
|---|---|---|
| Borland `rand()` step | 0x3F00E | ✅ 8000/8000 |
| `one_to` roll | 074e:0573 (0x7A53) | ✅ 8000/8000 |
| attack-speed divisor | 34f9:04ea (0x3547A) | ✅ 8000/8000 (**found+fixed a real bug**: the `+1` branch divides 2×weight) |
| effect_score (child core) | 2bd6:2296 (0x2DFF6) | ✅ 5000/5000 (base + Σ matching child magnitudes, floor 3) |

Target order (from the census gap + RE'd-not-ported lists, by call frequency):
the RNG family (done) → combat formulas (divisor 0x3547A, hit chance, damage) →
effect appliers → the actor-field helpers (0x160e5 class) → mapgen → the tail.
