# Turbo C reconstruction

`recomp/source` is a readable C89 reconstruction of the game code in the
shipped `original/game/qmajik/MAJIK.EXE`. It is not generated pseudocode: the
nineteen `.c` files are the recovered translation units, their shared data
structures live in headers, and the same sources compile for DOS, 32-bit C,
and 64-bit C.

## Maintained layout

| Path | Purpose |
| --- | --- |
| `source/` | Game C and shared semantic headers |
| `modern/` | SDL3/DOS compatibility and 64-bit runtime-state boundary |
| `candidates/` | Recovered Turbo C graphics/runtime library modules needed by verification |
| `dos/dosstate.asm` | Small exact DOS data/assembly contribution |
| `manifests/` | Function and object equivalence evidence |
| `program.json` | Whole-program object order, compiler flags, libraries, and entrypoints |
| `function-api-abi.json` | Recovered cross-unit calling API |
| `toolchain-sources.json` | Historical toolchain URLs, sizes, and hashes |
| `NAMING.md` | Naming and representation rules |
| `NAMING-catalog.md` | Verified record/address semantics used during source recovery |
| `SHARED-DEFINITIONS.md` | Header ownership and canonical shared-layout rules |

Generated objects, executables, compiler media, and exploratory output are
ignored. Historical raw Ghidra drafts and serialized recovery intermediates
remain available from Git tag `all-oracles-rust-port-complete`.

## Historical compiler

The executable identifies the Turbo C family and TLINK 2.0. OMF library-window
matching identifies the linked runtime as Turbo C 2.01 huge model.

Bootstrap the verified compiler and assembler media with:

```sh
nix develop path:. -c cargo run -q -p qmajik-recomp -- \
  bootstrap --version 2.01
```

The installed toolchain is stored below ignored `recomp/toolchains/tc201`.

## Exact DOS build

Recompile all game units and compare the link result with the original:

```sh
nix develop path:. -c tools/verify_exact.sh \
  gameinit mapall cellrm worldsys actorsys menuall commands itemcmd typeall \
  statall effacts navall fightall itemall poolmem parley display statview deitysys
```

The final gate is a byte-for-byte MZ comparison, not a normalized or semantic
comparison. Success prints `EXACT: still byte-identical`.

## Modern C builds

Both modern executables compile the same `source/*.c` files:

```sh
nix develop path:.#modern-c -c tools/build_modern_c.sh
nix develop path:.#modern64-c -c tools/build_modern64_c.sh
```

`modern/qmajik_dos_abi.h` maps historical calling and library interfaces to
portable C types. `modern/qmajik_modern.c` implements SDL3 windowing, input,
timing, sound, and DOS file operations. `modern/qmajik_runtime_state.c` owns
semantic runtime state needed only when native pointers are 64 bits.

No alternate gameplay implementation lives in the shim.

## Source rules

- Preserve C89 compatibility and the recovered public calling conventions.
- Keep `recomp/source` CRLF-normalized for Turbo C.
- Use shared headers for shared structures, declarations, and constants.
- Keep field access semantic; do not recover byte-offset access in game code.
- Prefer enums for closed numeric domains and hexadecimal only for bitwise
  masks or address evidence.
- Run the exact DOS gate after every source change.

Useful audits include:

```sh
tools/verify_source_syntax.sh
tools/audit_call_arity.py
tools/audit_conditionals.py
tools/audit_function_api.py
tools/audit_modern_io.py
tools/audit_shared_definitions.py
tools/check_semantic_source_access.sh
```

## Rust correspondence

The Rust gameplay translation is in `crates/qmajik/src`. Its modules mirror these
nineteen C units, and `tools/check_native_rust_port.py --require-complete`
compares the `// @c-function` annotations against the symbols in freshly built
64-bit C objects.
