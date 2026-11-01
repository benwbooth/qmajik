# Quik Majik Adventure

This repository ports *Quik Majik Adventure* (1991). It does not include the
original game: see [Game files](#game-files). It has two related forms:

- a checksum-exact Turbo C 2.01 reconstruction, also compilable as 32-bit and
  64-bit SDL3 C;
- a module-for-module 64-bit Rust translation using wgpu for video and SDL2
  for window/input/audio, extended into a playable full campaign with
  level-one progression, working stairs, restored quest items, an attainable
  ending, selectable difficulty, and save/load.

## Repository map

| Path | Contents |
| --- | --- |
| `recomp/source/` | Nineteen checksum-exact Turbo C game translation units and shared headers |
| `recomp/modern/` | Modern C compatibility, SDL3 I/O, timing, and 64-bit runtime state |
| `recomp/manifests/` | Function-level reconstruction evidence |
| `crates/qmajik/` | Nineteen direct Rust gameplay modules, semantic models, wgpu/SDL2 host, and native executable |
| `crates/recomp/` | Turbo C, OMF, TLINK, and executable-comparison tooling |
| `analysis/` | Current executable call graph and entrypoint catalog |
| `docs/` | Illustrated player guide, exhaustive generated catalogs, and source guide |
| `tools/` | Build, audit, parity, and checksum gates |

The modern C builds do not contain separate decompilations. Both compile
`recomp/source` through `recomp/modern`:

```text
recomp/source + Turbo C 2.01         -> 16-bit DOS MAJIK.EXE
recomp/source + i686 Clang + SDL3    -> 32-bit modern C game
recomp/source + x86-64 Clang + SDL3  -> 64-bit modern C game
recomp/source translated modulewise + campaign.rs -> 64-bit Rust full campaign
```

## Game files

The original executable, data files, and art are not distributed here. Copy your
own game files into `original/game/qmajik/` (ignored by git) before building: the
Rust build embeds `VGAPIC`, `VGATERR`, `DRAG1.EGA`, `DRAG2.EGA`, `MAJLOGO.EGA`, and
`RUMORS.H` from that folder and fails without them. Checksum, parity, and manual
tools also expect the original game there, and some expect captures that are not
included.

## Run the Rust game

```sh
nix develop
cargo run --release -p qmajik
```

The executable is self-contained: `include_bytes!` compiles the six read-only
resources used by the VGA path into the binary (`VGAPIC`, `VGATERR`,
`DRAG1.EGA`, `DRAG2.EGA`, `MAJLOGO.EGA`, and `RUMORS.H`). A data directory may
still be supplied as the first argument to override individual resources for
decoder development; missing overrides fall back to the embedded originals.

The translated gameplay modules use ordinary Rust structures rather than DOS
segments or serialized-memory offsets. Explicit traits preserve the platform
and cross-translation-unit boundaries. SDL2 supplies the native window,
keyboard, timing, and PC-speaker implementation; wgpu presents each completed
indexed game frame through a nearest-neighbour GPU compositor.

On the blue title menu, new quests default to the recovered Original balance;
`d` cycles Original, Story, and Balanced difficulty. `s` begins the selected
quest and `l` loads the single save slot. Every preset retains the full
level-one, zero-EPS campaign rather than the shareware bootstrap. During play,
`v` saves and uppercase `L` loads. The default slot is
`$XDG_DATA_HOME/qmajik/savegame.qms` or
`$HOME/.local/share/qmajik/savegame.qms`; `QMAJIK_SAVE_PATH` overrides it.
The slot uses a versioned binary Serde/bincode payload with a `QMAJIKSV`
signature rather than JSON.

## Manuals and source documentation

- [Player guide](docs/PLAYER_GUIDE.md) covers every command, classes, stats,
  experience and levelling, combat, inventory, spells, deities, monsters,
  items, survival strategy, and the restored full-campaign victory quest.
- [Source guide](docs/DEVELOPER_GUIDE.md) explains the three maintained builds,
  all gameplay modules, the semantic 64-bit data model, platform shims,
  constants and enum policy, rendering, timing, and verification invariants.

Regenerate the exact VGA illustrations and catalog Markdown with:

```sh
nix develop path:. -c cargo run -p qmajik --example generate_player_reference
```

Rebuild the PDF from the checked-in Markdown with:

```sh
uv run --with reportlab --with svglib --with pypdf --with pdfplumber \
  tools/build_player_manual_pdf.py
```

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
tools/verify_exact.sh
```

`check_native_rust_port.py` requires a tagged Rust counterpart for every
function exported by the nineteen modern C objects. The older framebuffer
parity tool remains useful when working from the historical
`all-oracles-rust-port-complete` tag, but full-frame parity after new-game setup
is intentionally not an acceptance gate for the Rust full campaign: its start,
generation balance, stairs, quest distribution, and ending now differ.

## Generated local state

These directories are intentionally ignored and may be removed at any time:

- `target/` — Cargo build output;
- `recomp/build/` — C objects and executables;
- `recomp/toolchains/` — verified historical compiler media;
- `testdata/` — optional downloaded test data.

The former 8086/DOS hybrid-port crates and their research worktrees are
preserved at Git tag `all-oracles-rust-port-complete`. They are not required to
build or verify the maintained DOS, modern C, or native Rust games.

## License

The code and documentation here are [MIT licensed](LICENSE). That license does not
cover the original Quik Majik Adventure game, its data, or its art, which are not
included and remain the property of their owners.
