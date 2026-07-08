# Function census — MAJIK.EXE ↔ Rust port

Regenerate with `python3 tools/function_census.py`. Machine-readable
detail (every entry) is in `function-census.csv`.

## Method

- **Function entries** = union of every CALL target (far calls carry a
  full `seg:off`; near calls are ndisasm-resolved) and every standard
  `push bp;mov bp,sp` prologue.
- **Class**: a function is **game-logic** if its body loads a game DATA
  segment (`0x4057/40ac/40ae/513b/5194/5340/21b3`); otherwise it's
  **library** (Borland CRT / BGI) and out of scope.
- **Status** cross-references citations of the function's address:
  **ported** (cited in `src/`), **RE'd** (cited in `docs/`),
  **oracle-tested** (cited in `tools/`), else **gap**.
- **Caveat**: status is a *citation proxy*. A function ported without
  citing its raw address (e.g. the RNG) reads as a gap — so PORTED is an
  under-count, and the gap list is where to look, not gospel.

## Snapshot

| bucket | count |
|---|---|
| total function entries | 950 |
| library (CRT/BGI, skip) | 491 |
| **game-logic functions** | **459** |
| — ported (in src) | 249 |
| — RE'd only (docs, not ported) | 185 |
| — oracle-only | 9 |
| — **gap** (no port/doc/oracle) | **16** |

**Game-logic ported: 54.2%** · **understood: 96.5%**

The ported→understood gap is the **wiring/translation backlog**: functions RE'd (or oracle-tested) but not yet a called Rust function.

## Gap functions by call frequency (verify/port first)

| flat | seg:off | called | size |
|---|---|---|---|
| 0x2d963 | 2000:d963 | 0 | 376B |
| 0x2e6a3 | 2000:e6a3 | 0 | 410B |
| 0x301e7 | 3000:01e7 | 0 | 903B |
| 0x305ce | 3000:05ce | 0 | 411B |
| 0x30b71 | 3000:0b71 | 0 | 43B |
| 0x3120a | 3000:120a | 0 | 426B |
| 0x31a0c | 3000:1a0c | 0 | 1164B |
| 0x32255 | 3000:2255 | 0 | 498B |
| 0x335ee | 3000:35ee | 0 | 283B |
| 0x345e2 | 3000:45e2 | 0 | 177B |
| 0x3589e | 3000:589e | 0 | 423B |
| 0x3ad5a | 3000:ad5a | 0 | 2207B |
| 0x3baa9 | 3000:baa9 | 0 | 473B |
| 0x3f4a6 | 3000:f4a6 | 0 | 61B |
| 0x3f512 | 3000:f512 | 0 | 48B |
| 0x3f542 | 3000:f542 | 0 | 73B |

## RE'd-but-not-ported by call frequency (wire these)

| flat | seg:off | called | size |
|---|---|---|---|
| 0x3f4e3 | 3000:f4e3 | 71 | 47B |
| 0x072e4 | 0000:72e4 | 33 | 61B |
| 0x160e5 | 1000:60e5 | 27 | 849B |
| 0x36be4 | 3000:6be4 | 21 | 296B |
| 0x0e18a | 0000:e18a | 19 | 149B |
| 0x38d78 | 3000:8d78 | 15 | 91B |
| 0x2bd6b | 2000:bd6b | 14 | 318B |
| 0x0570a | 0000:570a | 12 | 284B |
| 0x3f498 | 3000:f498 | 12 | 14B |
| 0x0deff | 0000:deff | 11 | 144B |
| 0x33eae | 3000:3eae | 11 | 169B |
| 0x3719d | 3000:719d | 11 | 354B |
| 0x38883 | 3000:8883 | 11 | 161B |
| 0x056dd | 0000:56dd | 10 | 23B |
| 0x05bb1 | 0000:5bb1 | 10 | 82B |
| 0x0d5d1 | 0000:d5d1 | 9 | 36B |
| 0x0b27c | 0000:b27c | 8 | 508B |
| 0x0dfed | 0000:dfed | 8 | 413B |
| 0x143f3 | 1000:43f3 | 8 | 896B |
| 0x21d59 | 2000:1d59 | 8 | 488B |
| 0x370a5 | 3000:70a5 | 8 | 248B |
| 0x38c72 | 3000:8c72 | 8 | 262B |
| 0x0b478 | 0000:b478 | 7 | 1288B |
| 0x23760 | 2000:3760 | 7 | 180B |
| 0x37f2e | 3000:7f2e | 7 | 67B |
