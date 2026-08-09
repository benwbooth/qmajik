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
```

Behavioral acceptance additionally requires the native runtime smoke, all
nineteen semantic C/Rust source-unit oracles, deterministic framebuffer
parity, and the exact DOS executable gate documented in the root README.
