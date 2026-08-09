# Native Rust port

This crate is the direct native Rust translation of the checksum-exact C
reconstruction in `recomp/source`. It is separate from the emulator-backed
`qmajik` binary and the older partial `port` crate so those remain usable as
oracles during the migration.

The final module boundary is deliberately mechanical: each of the nineteen C
translation units maps to one same-named Rust module. Shared C headers map to
`model`, while DOS, SDL, file, input, timing, graphics, and audio operations map
to explicit traits in `platform`.

A C function counts as translated only when its Rust implementation carries an
`@c-function` annotation. The audit denominator comes from symbols actually
compiled into the 64-bit C objects, not from inactive preprocessor branches:

```sh
tools/check_native_rust_port.py
tools/check_native_rust_port.py --require-complete
```

The second command is the totality gate and intentionally fails until all C
functions have real implementations. It must be green before the Rust game is
described as feature-complete.

The item, action, bestiary, and menu definitions are ordinary semantic Rust
values in `src/catalogs.rs`. They are generated from the typed C initializers,
not from an executable byte image, and can be reproduced with:

```sh
nix develop path:.#modern64-c -c tools/generate_native_catalogs.py
```

The generator compiles a development-only C dumper, reads named fields and
typed table links, and emits fully named Rust struct literals. The shipped Rust
crate neither links to C nor parses serialized DOS memory.

Routine checks for the current translated slice are:

```sh
cargo test -p qmajik-native
cargo clippy -p qmajik-native --all-targets -- -D warnings
nix develop path:.#modern64-c -c tools/test_native_worldsys_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_deitysys_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_poolmem_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_cellrm_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_actorsys_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_navall_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_parley_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_statview_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_itemcmd_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_menuall_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_display_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_commands_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_effacts_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_typeall_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_itemall_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_fightall_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_statall_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_mapall_oracle.sh
nix develop path:.#modern64-c -c tools/test_native_gameinit_oracle.sh
```

Current checked-in coverage is deliberately reported by the audit rather than
by prose. The crate does not yet provide a game executable.

Completion additionally requires the existing full modern-C gameplay/quit
smokes, the exact DOS checksum gate, and replay comparisons between the native
Rust binary and the modern C oracle.
