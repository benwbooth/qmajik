#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
build_root=$(mktemp -d)
trap 'rm -rf "$build_root"' EXIT

compiler=${QMAJIK_CC:-${CC:-clang}}
read -r -a sdl_cflags <<<"$(pkg-config --cflags sdl3)"
read -r -a sdl_libs <<<"$(pkg-config --libs sdl3)"

source_common=(
    "$compiler" -std=c89 -O0 -DQMAJIK_MODERN -DQMAJIK_MODERN64
    -Qunused-arguments
    "-DQMAJIK_DEFAULT_GAME_ROOT=\"$repo_root/original/game/qmajik\""
    -Dfar= -Dnear= -Dhuge= -Dinterrupt= -Dpascal= -Dcdecl=
    -D__HUGE__=1 -D__TURBOC__=0x0201
    -fshort-enums -fno-common -fno-zero-initialized-in-bss
    -ffunction-sections -fdata-sections
    -Wno-unknown-pragmas
    -include "$repo_root/recomp/modern/qmajik_dos_abi.h"
    -I"$repo_root/recomp/source"
    -I"$repo_root/recomp/modern"
    -I"$repo_root/recomp/candidates"
    -I"$repo_root/recomp/toolchains/tc201/TC/INCLUDE"
    "${sdl_cflags[@]}"
)

objects=()
for source_file in "$repo_root"/recomp/source/*.c; do
    source_name=$(basename "$source_file" .c)
    object_file="$build_root/$source_name.o"
    extra_flags=()
    if [[ $source_name == gameinit ]]; then
        extra_flags=(-Dmain=qmajik_recovered_main)
    fi
    "${source_common[@]}" "${extra_flags[@]}" -w -c "$source_file" -o "$object_file"
    objects+=("$object_file")
done

runtime_state_object="$build_root/qmajik_runtime_state.o"
"${source_common[@]}" -w -c "$repo_root/recomp/modern/qmajik_runtime_state.c" \
    -o "$runtime_state_object"
objects+=("$runtime_state_object")

host_object="$build_root/qmajik_modern.o"
"$compiler" -std=c89 -O0 -DQMAJIK_MODERN -DQMAJIK_MODERN64 \
    -Qunused-arguments \
    "-DQMAJIK_DEFAULT_GAME_ROOT=\"$repo_root/original/game/qmajik\"" \
    -I"$repo_root/recomp/modern" "${sdl_cflags[@]}" -w \
    -ffunction-sections -fdata-sections \
    -c "$repo_root/recomp/modern/qmajik_modern.c" -o "$host_object"
objects+=("$host_object")

dumper_object="$build_root/dump_native_catalogs.o"
"${source_common[@]}" -w -c "$repo_root/tools/dump_native_catalogs.c" \
    -o "$dumper_object"
objects+=("$dumper_object")

"$compiler" -Qunused-arguments -Wl,--gc-sections "${objects[@]}" \
    "${sdl_libs[@]}" -o "$build_root/dump-native-catalogs"
"$build_root/dump-native-catalogs"
