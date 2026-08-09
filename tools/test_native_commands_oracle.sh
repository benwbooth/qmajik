#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
build_root="$repo_root/recomp/build/native-rust-oracle/commands"
mkdir -p "$build_root"

compiler=${QMAJIK_CC:-clang}
read -r -a sdl_cflags <<<"$(pkg-config --cflags sdl3)"

common=(
    "$compiler" -std=c89 -O2 -DQMAJIK_MODERN -DQMAJIK_MODERN64
    -Qunused-arguments
    -Dfar= -Dnear= -Dhuge= -Dinterrupt= -Dpascal= -Dcdecl=
    -D__HUGE__=1 -D__TURBOC__=0x0201
    -fshort-enums -ffunction-sections -fdata-sections
    -include "$repo_root/recomp/modern/qmajik_dos_abi.h"
    -I"$repo_root/recomp/source"
    -I"$repo_root/recomp/modern"
    -I"$repo_root/recomp/candidates"
    -I"$repo_root/recomp/toolchains/tc201/TC/INCLUDE"
    "${sdl_cflags[@]}"
    -w
)

"${common[@]}" -c "$repo_root/recomp/source/commands.c" \
    -o "$build_root/commands.o"
"${common[@]}" -c "$repo_root/tools/test_native_commands_oracle.c" \
    -o "$build_root/harness.o"
"$compiler" -Qunused-arguments -Wl,--gc-sections \
    "$build_root/commands.o" "$build_root/harness.o" \
    -o "$build_root/commands-oracle"
"$build_root/commands-oracle"
printf 'native Rust command chain semantics match compiled 64-bit C\n'
