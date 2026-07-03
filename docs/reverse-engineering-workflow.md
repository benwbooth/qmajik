# Reverse-Engineering Workflow

The port should be binary-first: disassemble `MAJIK.EXE`, recover behavior into
small Rust modules, and continuously compare the Rust behavior against the DOS
game as an oracle.

## Ground Rules

- Treat `original/` as immutable input.
- Put generated disassembly, screenshots, traces, and decoded resources under
  `analysis/`.
- Keep recovered Rust behavior small and named. Do not create placeholder game
  systems until the corresponding original behavior has evidence.
- Use agents for bounded slices with disjoint ownership, then integrate into the
  main branch after review.

## Tooling

Enter the dev shell:

```sh
nix develop path:/home/ben/src/qmajik
```

The explicit `path:` reference lets Nix evaluate uncommitted workflow edits
while the repo is still being bootstrapped.

Generate MZ metadata, load image, relocations, and strings:

```sh
./tools/mz_extract.py
```

Generate a first-pass 16-bit flat disassembly with `ndisasm`:

```sh
./tools/disassemble_ndisasm.sh
```

This produces `analysis/disasm/majik/raw/majik.ndisasm.asm`. It is a flat 16-bit
disassembly of the MZ load image, so treat it as an index. Function boundaries
and far-call targets still need to be recovered with relocation-aware analysis.

Generate MZ-aware radare2/rabin2 artifacts:

```sh
./tools/r2_extract.sh
```

Use `rabin2/r2` as the container-aware disassembly front door, `ndisasm` as the
raw linear cross-check, and Ghidra for decompiler work. Local `objdump` is not a
good primary tool here because it does not recognize the MZ container.
r2 analysis currently reports an invalid-memory warning near `0x00053340`; use
its function list as a seed, not as ground truth.

Run the original game through DOSBox:

```sh
./tools/oracle_run_original.sh
```

The launch path has been smoke-tested with DOSBox Staging 0.82.2 from the Nix
dev shell. The oracle config pins `cpu_cycles=3000` for repeatable timing and
writes captures under `analysis/oracle/capture` by default.

Write the oracle DOSBox config without launching the game:

```sh
./tools/oracle_run_original.sh --dry-run
```

Capture screenshots through DOSBox's screenshot hotkeys on an X11/Xwayland
display:

```sh
./tools/oracle_run_original.sh --x11-capture --capture-delay 18
```

The capture automation uses `xdotool` to send `Alt+F5` and `Ctrl+F5`. It is
display-manager dependent; if focus/hotkeys are blocked, launch the script
without `--x11-capture` and press those hotkeys manually after the game reaches
graphics mode. DOSBox writes screenshots to the configured capture directory.

## Agent Workstreams

1. Binary map agent
   - Inputs: `analysis/disasm/majik/meta/mz-header.json`,
     `meta/relocations.tsv`, `meta/strings.tsv`, `raw/majik.ndisasm.asm`,
     `r2/entry.asm`, `r2/functions.tsv`, and `r2/functions.json`.
   - Output: function/segment map, named entry points, and evidence notes.
   - Current seed map: `docs/decompilation-map.md`.

2. Data resource agent
   - Inputs: `.PIC`, `.TERR`, `.EGA`, `.TIF`, `RUMORS.H`.
   - Output: decoders, PNG sheets, decoded text, and format notes.
   - Current Rust seed: `qmajik::original::rumors` and
     `qmajik::original::{packed,sheets}`.

3. Oracle agent
   - Inputs: DOSBox config and original game payload.
   - Output: deterministic launch/capture scripts and comparison fixtures.

4. Rust port agent
   - Inputs: reviewed behavior notes and decoded resources.
   - Output: narrow Rust modules with tests against oracle fixtures.

## Oracle Strategy

The oracle should start simple:

1. Capture startup/menu/command-list screenshots from the DOS game.
2. Record deterministic keyboard scripts for narrow interactions.
3. Compare Rust render/output state against captured oracle frames or decoded
   state traces.
4. Expand coverage one subsystem at a time: visibility, movement, item pickup,
   combat, monsters, spells, and dungeon generation.

Decoded resource sheets can be regenerated before image comparison with:

```sh
cargo run -- export-sheets original/game/qmajik analysis/images/resource-sheets
```

The original game appears to use random generation, so deterministic comparison
will likely require either controlling DOS timer/random inputs or selecting
short interactions whose visible state can be captured and normalized.

## Current Binary Facts

- File size: 383,563 bytes (`0x5da4b`)
- MZ header size: 42,496 bytes (`0xa600`)
- Load image size: 341,067 bytes (`0x5344b`)
- Relocation entries: 10,610 (`0x2972`), starting at header offset `0x22`
- Entry CS:IP: `0000:0000`, file offset `0xa600`
- Ghidra recognizes the loader/language as old-style DOS MZ,
  `x86:LE:16:Real Mode:default`.

Initial agent split by flat image ranges:

- `00000-0ffff`
- `10000-1ffff`
- `20000-2ffff`
- `30000-3ffff`
- `40000-5344b`
