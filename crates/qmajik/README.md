# Native Rust game

`qmajik` combines the direct semantic translation of the checksum-exact C
game, the native runtime, and the SDL2 host in one crate.

Each of the nineteen compiled C translation units has one same-named Rust
module:

```text
gameinit  mapall   cellrm    worldsys  actorsys  menuall  commands
itemcmd   typeall  statall   effacts   navall    fightall itemall
poolmem   parley   display   statview  deitysys
```

`model.rs` contains the shared semantic structures and typed identities that
replace 16-bit far pointers. `platform.rs` contains the small I/O traits used
by translated code. `catalogs.rs` contains named, generated definitions from
the recovered C data. `runtime.rs` owns the former translation-unit globals
and composes the translated modules. `backend.rs` and `host.rs` implement the
native framebuffer, SDL2 window and input, timing, and PC-speaker audio.

The executable embeds the six read-only resources reached by its VGA path:
`VGAPIC`, `VGATERR`, `DRAG1.EGA`, `DRAG2.EGA`, `MAJLOGO.EGA`, and `RUMORS.H`.
Run it without a data-directory argument for a self-contained game, or pass a
directory as the first argument to override individual files while developing
or comparing resource decoders.

The repository [source guide](../../docs/DEVELOPER_GUIDE.md) documents every
module boundary, the typed arena/pointer conversion, catalog representation,
numeric-type and enum policy, host timing, and required acceptance gates. The
[player guide](../../docs/PLAYER_GUIDE.md) is the gameplay-level companion.

Every translated function carries a `// @c-function name` annotation. Check
the one-to-one coverage against freshly compiled 64-bit C objects with:

```sh
nix develop path:.#modern64-c -c tools/build_modern64_c.sh
tools/check_native_rust_port.py --require-complete
```

Routine crate gates are:

```sh
cargo test -p qmajik
cargo clippy -p qmajik --all-targets -- -D warnings
cargo run --release -p qmajik
```

Behavioral acceptance additionally requires the native runtime smoke, all
nineteen semantic C/Rust source-unit oracles, deterministic framebuffer
parity, and the exact DOS executable gate documented in the root README.
