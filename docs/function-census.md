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
| — RE'd only (docs, not ported) | 145 |
| — oracle-only | 9 |
| — **gap** (no port/doc/oracle) | **56** |

**Game-logic ported: 54.2%** · **understood: 87.8%**

The ported→understood gap is the **wiring/translation backlog**: functions RE'd (or oracle-tested) but not yet a called Rust function.

## Gap functions by call frequency (verify/port first)

| flat | seg:off | called | size |
|---|---|---|---|
| 0x0dfed | 0000:dfed | 8 | 413B |
| 0x08d78 | 0000:8d78 | 2 | 91B |
| 0x0cac0 | 0000:cac0 | 2 | 325B |
| 0x05f5e | 0000:5f5e | 1 | 50B |
| 0x05f90 | 0000:5f90 | 1 | 39B |
| 0x083e4 | 0000:83e4 | 1 | 100B |
| 0x0c6ab | 0000:c6ab | 1 | 40B |
| 0x0d058 | 0000:d058 | 1 | 50B |
| 0x0de87 | 0000:de87 | 1 | 72B |
| 0x0df97 | 0000:df97 | 1 | 86B |
| 0x0f29b | 0000:f29b | 1 | 139B |
| 0x05959 | 0000:5959 | 0 | 141B |
| 0x09c43 | 0000:9c43 | 0 | 92B |
| 0x0e21f | 0000:e21f | 0 | 14B |
| 0x16436 | 1000:6436 | 0 | 256B |
| 0x166dc | 1000:66dc | 0 | 236B |
| 0x1aa13 | 1000:aa13 | 0 | 1231B |
| 0x22063 | 2000:2063 | 0 | 192B |
| 0x22123 | 2000:2123 | 0 | 192B |
| 0x23a1d | 2000:3a1d | 0 | 54B |
| 0x23ce1 | 2000:3ce1 | 0 | 195B |
| 0x23da4 | 2000:3da4 | 0 | 208B |
| 0x2452a | 2000:452a | 0 | 142B |
| 0x25167 | 2000:5167 | 0 | 44B |
| 0x25193 | 2000:5193 | 0 | 208B |
| 0x25639 | 2000:5639 | 0 | 173B |
| 0x256e6 | 2000:56e6 | 0 | 207B |
| 0x257fa | 2000:57fa | 0 | 44B |
| 0x26e2f | 2000:6e2f | 0 | 371B |
| 0x26fa2 | 2000:6fa2 | 0 | 371B |
| 0x27115 | 2000:7115 | 0 | 371B |
| 0x278e5 | 2000:78e5 | 0 | 44B |
| 0x28688 | 2000:8688 | 0 | 1145B |
| 0x2bc4c | 2000:bc4c | 0 | 136B |
| 0x2c8bc | 2000:c8bc | 0 | 682B |
| 0x2cb66 | 2000:cb66 | 0 | 385B |
| 0x2ceee | 2000:ceee | 0 | 139B |
| 0x2cf79 | 2000:cf79 | 0 | 216B |
| 0x2d051 | 2000:d051 | 0 | 523B |
| 0x2d73f | 2000:d73f | 0 | 421B |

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
| 0x143f3 | 1000:43f3 | 8 | 896B |
| 0x21d59 | 2000:1d59 | 8 | 488B |
| 0x370a5 | 3000:70a5 | 8 | 248B |
| 0x38c72 | 3000:8c72 | 8 | 262B |
| 0x0b478 | 0000:b478 | 7 | 1288B |
| 0x23760 | 2000:3760 | 7 | 180B |
| 0x37f2e | 3000:7f2e | 7 | 67B |
| 0x04716 | 0000:4716 | 6 | 49B |
