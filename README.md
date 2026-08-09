# Quik Majik Adventure

This repository preserves and ports *Quik Majik Adventure* (1991) in three
forms built from the same recovered behavior:

- the original 16-bit DOS game and data files;
- a checksum-exact Turbo C 2.01 reconstruction, also compilable as 32-bit and
  64-bit SDL3 C;
- a direct, file-for-file 64-bit Rust translation using SDL2.

## Repository map

| Path | Contents |
| --- | --- |
| `original/game/qmajik/` | Original DOS executable and runtime data files |
| `original/archive/` | Immutable imported game archive |
| `original/exodos/` | Original eXoDOS launcher metadata |
| `recomp/source/` | Nineteen checksum-exact Turbo C game translation units and shared headers |
| `recomp/modern/` | Modern C compatibility, SDL3 I/O, timing, and 64-bit runtime state |
| `recomp/manifests/` | Function-level reconstruction evidence |
| `crates/game/` | Nineteen direct Rust gameplay modules plus semantic models |
| `crates/qmajik/` | Native Rust executable and SDL runtime composition |
| `crates/host/` | Small SDL2 window, keyboard, timing, and speaker-audio host |
| `crates/recomp/` | Turbo C, OMF, TLINK, and executable-comparison tooling |
| `analysis/` | Current executable call graph and entrypoint catalog |
| `tools/` | Build, audit, parity, and checksum gates |

The modern C builds do not contain separate decompilations. Both compile
`recomp/source` through `recomp/modern`:

```text
recomp/source + Turbo C 2.01         -> 16-bit DOS MAJIK.EXE
recomp/source + i686 Clang + SDL3    -> 32-bit modern C game
recomp/source + x86-64 Clang + SDL3  -> 64-bit modern C game
recomp/source translated modulewise  -> 64-bit Rust game
```

## Run the Rust game

```sh
nix develop
cargo run --release -p qmajik
```

The executable finds `original/game/qmajik` by default. A different game-data
directory may be supplied as the first argument.

The gameplay crate has no SDL, DOS, segmented-address, or serialized-memory
dependency. Ordinary Rust structures represent game state; explicit traits
form the platform and cross-translation-unit boundaries.

## Build the modern C games

```sh
nix develop path:.#modern-c -c tools/build_modern_c.sh
nix develop path:.#modern64-c -c tools/build_modern64_c.sh
```

Generated binaries are written below the ignored `recomp/build/` directory:

```text
recomp/build/modern-game/qmajik-c-modern
recomp/build/modern64-game/qmajik-c-modern64
```

## Rebuild the original DOS executable

The compiler and linker media are reproducibly bootstrapped into the ignored
`recomp/toolchains/` directory:

```sh
nix develop path:. -c cargo run -q -p qmajik-recomp -- \
  bootstrap --version 2.01
```

Recompile all nineteen game units, link them with Turbo C/TLINK, and compare
the result byte-for-byte with the shipped executable:

```sh
nix develop path:. -c tools/verify_exact.sh \
  gameinit mapall cellrm worldsys actorsys menuall commands itemcmd typeall \
  statall effacts navall fightall itemall poolmem parley display statview deitysys
```

A successful run ends with:

```text
EXACT: still byte-identical
```

## Verification

The main acceptance gates are:

```sh
cargo test --workspace
cargo clippy --workspace --all-targets -- -D warnings

nix develop path:.#modern64-c -c tools/verify_modern_shim.sh
tools/check_native_rust_port.py --require-complete
tools/test_native_rust_runtime.sh
tools/test_native_rust_frame_parity.sh
tools/verify_exact.sh
```

`check_native_rust_port.py` requires a tagged Rust counterpart for every
function exported by the nineteen modern C objects. The framebuffer parity
gate executes deterministic command sequences in both native implementations
and compares their complete indexed frames byte-for-byte.

## Generated local state

These directories are intentionally ignored and may be removed at any time:

- `target/` — Cargo build output;
- `recomp/build/` — C objects and executables;
- `recomp/toolchains/` — verified historical compiler media;
- `testdata/` — optional downloaded test data.

The former 8086/DOS hybrid-port crates and their research worktrees are
preserved at Git tag `all-oracles-rust-port-complete`. They are not required to
build or verify the maintained DOS, modern C, or native Rust games.
