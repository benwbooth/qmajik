# Rust game translation

`qmajik-game` is the direct semantic translation of the checksum-exact C game
in `recomp/source`.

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
the recovered C data.

The crate deliberately has no SDL, DOS, C, FFI, executable-parser, or emulator
dependency. The composition in `../qmajik` owns runtime state and implements
the platform and cross-unit service traits.

Every translated function carries a `// @c-function name` annotation. Check
the one-to-one coverage against freshly compiled 64-bit C objects with:

```sh
nix develop path:.#modern64-c -c tools/build_modern64_c.sh
tools/check_native_rust_port.py --require-complete
```

Routine crate gates are:

```sh
cargo test -p qmajik-game
cargo clippy -p qmajik-game --all-targets -- -D warnings
```

Behavioral acceptance additionally requires the native runtime smoke, all
nineteen semantic C/Rust source-unit oracles, deterministic framebuffer
parity, and the exact DOS executable gate documented in the root README.
