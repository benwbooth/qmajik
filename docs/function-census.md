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
| — ported (in src) | 318 |
| — RE'd only (docs, not ported) | 128 |
| — oracle-only | 6 |
| — **gap** (no port/doc/oracle) | **7** |

**Game-logic ported: 69.3%** · **understood: 98.5%**

The ported→understood gap is the **wiring/translation backlog**: functions RE'd (or oracle-tested) but not yet a called Rust function.

## Gap functions by call frequency (verify/port first)

| flat | seg:off | called | size |
|---|---|---|---|
| 0x2d963 | 2000:d963 | 0 | 376B |
| 0x2e6a3 | 2000:e6a3 | 0 | 410B |
| 0x301e7 | 3000:01e7 | 0 | 903B |
| 0x305ce | 3000:05ce | 0 | 411B |
| 0x31a0c | 3000:1a0c | 0 | 1164B |
| 0x335ee | 3000:35ee | 0 | 283B |
| 0x3ad5a | 3000:ad5a | 0 | 2207B |

## RE'd-but-not-ported by call frequency (wire these)

| flat | seg:off | called | size |
|---|---|---|---|
| 0x3f4e3 | 3000:f4e3 | 71 | 47B |
| 0x160e5 | 1000:60e5 | 27 | 849B |
| 0x36be4 | 3000:6be4 | 21 | 296B |
| 0x2bd6b | 2000:bd6b | 14 | 318B |
| 0x0570a | 0000:570a | 12 | 284B |
| 0x3719d | 3000:719d | 11 | 354B |
| 0x38883 | 3000:8883 | 11 | 161B |
| 0x0dfed | 0000:dfed | 8 | 413B |
| 0x143f3 | 1000:43f3 | 8 | 896B |
| 0x21d59 | 2000:1d59 | 8 | 488B |
| 0x38c72 | 3000:8c72 | 8 | 262B |
| 0x0b478 | 0000:b478 | 7 | 1288B |
| 0x1b3aa | 1000:b3aa | 5 | 511B |
| 0x074e7 | 0000:74e7 | 4 | 137B |
| 0x32991 | 3000:2991 | 4 | 1000B |
| 0x37f71 | 3000:7f71 | 4 | 327B |
| 0x38924 | 3000:8924 | 4 | 168B |
| 0x3a0f3 | 3000:a0f3 | 4 | 381B |
| 0x0d1c6 | 0000:d1c6 | 3 | 150B |
| 0x380b8 | 3000:80b8 | 3 | 322B |
| 0x389cc | 3000:89cc | 3 | 162B |
| 0x38b28 | 3000:8b28 | 3 | 167B |
| 0x3f380 | 3000:f380 | 3 | 80B |
| 0x3f3d0 | 3000:f3d0 | 3 | 93B |
| 0x0757e | 0000:757e | 2 | 464B |
