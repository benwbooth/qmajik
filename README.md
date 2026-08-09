# Quik Majik Adventure — reconstructed C and native Rust ports

This repository contains a checksum-exact Turbo C reconstruction of *Quik
Majik Adventure* (1991), a 64-bit modern-C/SDL port, and a direct native Rust
translation. The Rust gameplay modules map one-for-one to the nineteen C
translation units and do not execute, link, or parse `MAJIK.EXE`.

The original executable and the emulator remain verification oracles. The
recovered DOS build is required to remain byte-identical, all 520 compiled C
functions have machine-audited Rust counterparts, each source unit has a
semantic C/Rust oracle, and deterministic SDL replays compare complete indexed
framebuffers between the modern C and Rust games.

## Native 64-bit Rust game

From the repository's Nix development shell:

```sh
nix develop
cargo run --release -p qmajik-native-app -- original/game/qmajik
```

The executable uses the original game data files through semantic file I/O,
SDL2 for its window, keyboard, timing, and PC-speaker audio, and ordinary
64-bit Rust pointers and collections for game state. The direct translation is
in `crates/native-game`; `crates/native-qmajik` is the host composition.

The principal completion gates are:

```sh
tools/check_native_rust_port.py --require-complete
tools/test_native_rust_runtime.sh
tools/test_native_rust_frame_parity.sh
tools/verify_exact.sh
```

## Why the original-binary oracle exists

Three earlier attempts stalled at a local maximum. Each declared functions "verified" against
*models* of the original — Python mirrors with stubbed callees, synthetic environments, difftests
that never executed the real binary. The last one reported 457/457 functions verified while the
game was not wired together and the Rust had never run against the binary once.

The root cause was that **"done" was a claim rather than a measurement**. So:

- the original binary executes continuously, right next to the port;
- every ported function is checked against it *on real gameplay inputs*, not synthesised ones;
- every progress number is computed from recorded evidence, and no number can be asserted by hand.

## How it works

One process holds a flat `Vec<u8>` of DOS RAM and a hand-written 8086 interpreter running the real
`MAJIK.EXE` load image. A hook table maps original function entry addresses to ported Rust
functions; when the CPU reaches a hooked address, Rust runs instead.

A ported function never touches raw DOS memory. It declares a *footprint* of typed state; the
harness marshals that state into native Rust structs, runs the port, and marshals back. Game logic
sees named fields — never `seg:off`, never a raw address.

### Segments cannot leak, by construction

`Seg`, `FarPtr`, and all segment arithmetic live in `crates/x86` and are **not re-exported**. The
crate graph makes leakage a compile error rather than something a reviewer has to catch:

```
x86      -> (nothing)      segments exist here and only here
video    -> (nothing)      EGA planar hardware; no DOS, no game, no host
dos      -> x86, video     INT shims take DS:DX etc. — the original-shim layer
state    -> (nothing)      codecs take &[u8] + linear u32. No segments, no DOS.
port     -> state          cannot name a segment: does not depend on x86 or dos
host     -> (nothing)      SDL / audio / input. Takes RGB frames, emits events.
harness  -> x86, dos, state, port
qmajik   -> dos, host, video    the binary that wires them together
```

`crates/port` and `crates/host` do not list `x86` or `dos` in their manifests, so segment types are
not in scope for either game logic or the I/O layer.

Video memory is marshalled state like everything else: native side is `Surface { w, h, pixels }` in
indexed colour, DOS side is EGA planar, and the codec between them is the same property-tested
lossless round-trip pair used for every other structure. Without that, a ported drawing function
writing to an abstract surface would silently diverge from emulated BGI code writing planar bytes
to `0xA0000`.

## What "done" means

Three text artifacts, only **one** of which is written by hand:

| Artifact | Origin | Role |
|---|---|---|
| `analysis/functions.toml` | generated (Ghidra headless) | the denominator: addresses, sizes, call edges |
| `analysis/symbols.toml` | **hand-authored** | the RE notebook: `id -> name, kind, notes`, for functions not yet ported |
| `verification/report.json` | generated (harness) | the evidence, stamped with binary hash + commit + trace-corpus id |

Once a function is ported, its Rust source is authoritative and `cargo xtask status` **errors** if
the source and `symbols.toml` disagree on name or address.

### Verification levels, computed per function

- **L0** — unported, emulated.
- **L1** — ported and hooked; the golden runs still complete.
- **L2** — shadow-differential clean across the whole golden corpus. For *every* call, original and
  port agree on return registers, callee-saved registers, the complete memory delta, the I/O port
  trace, and the sequence of calls made — **and** the declared footprint is complete, meaning the
  original touched no memory outside it.
- **L3** — L2 plus thorough exercise: enough distinct call sites, enough distinct argument classes,
  and enough of the original function's basic blocks reached.

L3 is the bar. Because it is measured, it cannot be claimed.

### Progress metrics

`cargo xtask status` reports:

- **Dynamic port coverage** — % of instructions executed across the golden corpus that ran as native
  Rust. The headline number.
- **Reachable static coverage** — % of ever-executed functions at L3.
- **Structure coverage** — % of memory bytes touched during golden runs that a typed declaration
  claims. Measures how much of the data model is still unknown.
- **Residual** — functions no golden run ever executed, split into "plausibly reachable, untested"
  and "likely dead". The honest tail, always visible.
- **Next up** — top unported functions by dynamic instruction weight.

## The binary

`original/game/qmajik/MAJIK.EXE`, sha256 `42a786b1062c55fd49af19ddf747184ec650b629a7db85e26b70e33a930818cb`.
The harness refuses to run against any other hash.

- Turbo C 2.0 (1988), MZ real mode, large memory model, no overlays, **no floating point** (the
  binary's own strings show the printf FP formatter was never linked).
- 341,067-byte load image, 10,610 relocations. Code approx `0x00000–0x40570`, static data approx
  `0x40570–0x5340B`.
- Graphics go through linked `graphics.lib` into `EGAVGA.BGI`, which is **loaded from disk at
  runtime** — so hook addresses are module-relative `(module, offset)`, never bare MAJIK offsets.

## Layout

```
crates/x86/     hand-written 8086 interpreter + flat memory bus. No DOS, no game knowledge.
crates/video/   EGA planar hardware: latches, write modes, decode to indexed pixels.
crates/dos/     MZ loader, PSP/BDA/IVT, INT shims, deterministic clock and disk.
crates/host/    SDL2 window, keyboard, PC-speaker audio. Knows nothing about DOS.
crates/qmajik/  the playable emulator-oracle binary.
crates/native-game/   one Rust module per recovered C translation unit.
crates/native-qmajik/ native 64-bit SDL2 executable and runtime composition.
recomp/         checksum-exact Turbo C source plus the modern-C host shim.
original/       untouched game files. Ground truth, never modified.
```

Remaining crates (`state`, `port`, `harness`, `xtask`) are added at the milestone that needs them,
rather than sitting empty.

### Playing it

```sh
cargo run --release -p qmajik-native-app -- original/game/qmajik  # direct Rust port
cargo run --release -p qmajik                                    # emulator oracle
```

The native game accepts the recovered DOS key bindings, including the arrow
keys and numeric keypad. `s` starts the game from the menu. `QMAJIK_SPEED=4`
applies only to the emulator oracle.

`cargo run --release -p dos --example session -- out/` plays a fixed key script with no display
attached and writes a screenshot at each step. Everything is deterministic, so the same script
always produces the same frames — which is the shape the golden-run harness will take.

### Building out the DOS layer

`cargo run -p dos --example boot` runs MAJIK.EXE until it asks for something not yet implemented,
then reports the call and the address that made it. Implement that call, run again. Because
unimplemented calls stop the machine rather than returning a plausible value, the binary decides
the order the work happens in and nothing gets silently faked.

## Building and testing

```sh
nix develop                      # toolchain: rustc, ghidra, radare2, python+unicorn, SDL2
cargo run --release -p qmajik-native-app -- original/game/qmajik
cargo test --workspace
cargo test -p x86                # 8086 quirk tests; run everywhere, no download needed
./tools/fetch-cpu-tests.sh       # 792 MB of hardware test vectors -> testdata/ (gitignored)
cargo test -p x86 --release conformance -- --nocapture   # the full corpus gate
```

### Interpreter conformance

**2,966,551 / 2,966,551** hardware-captured vectors pass across 324 opcode files, with **no
exemptions** — registers, flags and memory compared exactly, minus only the bits the corpus itself
marks undefined for a given opcode.

Behaviour the corpus forced us to get right that a reasonable implementation gets wrong — each one
pinned by a test in `crates/x86/tests/quirks.rs`:

- `0x60–0x6F` are aliases of the Jcc row, not the 186's PUSHA/POPA/BOUND.
- `D0–D3 /6` is SETMO, an undocumented "set to all ones", not a second encoding of SHL.
- `PUSH SP` stacks the *decremented* value; every later x86 stacks the original.
- Shift counts are **not** masked to five bits, so `shl al, cl` with `cl = 32` really clears AL.
- DAA/DAS shift their high-correction threshold from `0x99` to `0x9F` when AF arrives set, and
  carry depends only on that threshold test — both contradict the published algorithm.
- `IDIV r/m8` traps on a quotient of −128 even though it fits: the magnitude limit is the same for
  both signs, so IDIV can never produce the most negative value.
- A REP prefix on IDIV negates the quotient. Unsigned DIV is untouched by it.
- Divide overflow stacks the flags of the pre-check comparison, not the flags on entry.
- IDIV's *other* overflow path — where the divide core completes but the sign fixup rejects the
  quotient — stacks the flags of the divide loop's last comparison, carry cleared. Getting this
  right meant imitating the microcode: `tmpa:tmpc` is one double-width shift register, the
  accumulator collects the quotient's *complement* because a successful subtraction clears carry,
  and the trap fires on `NCY` after a final rotate. Structure follows
  [Ken Shirriff's reverse-engineering of the 8086 divide microcode](https://www.righto.com/2023/04/reverse-engineering-8086-divide-microcode.html).

## Milestones

| | | Status |
|---|---|---|
| M0 | Clean slate, workspace scaffold | done |
| M1 | 8086 interpreter, proven against hardware test vectors before it ever boots the game | done |
| M2 | MZ loader, DOS/BIOS shims, virtual clock and disk — reaches the title screen headless | done |
| M3 | SDL2 window, EGA decode, PC speaker, live input — **playable, 100% emulated** | done |
| M4 | Ghidra extraction, coverage recording, golden runs. `xtask status` honestly reports 0% | |
| M5 | `#[port]` macro, marshal codegen, shadow-differential — proved on 3 leaf functions | |
| M6+ | Port by dynamic weight, hottest first | |
| Final | Delete the interpreter — allowed only at 100% dynamic coverage with every executed function at L3 | |

## Prior attempts

Branches `master`, `rewrite`, and `validated-port` hold the three earlier campaigns. They are kept
for archaeology only. **Nothing in them is verified in the sense this project means it** — treat any
claim there as a hint to be re-derived from the binary, never as a fact. If a DOS-shim detail proves
stubborn, `git show validated-port:tools/emu_boot.py` had a working Unicorn boot harness.
