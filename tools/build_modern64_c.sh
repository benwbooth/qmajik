#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
build_root="$repo_root/recomp/build/modern64-game"
object_root="$build_root/objects"
mkdir -p "$object_root"

compiler=${QMAJIK_CC:-${CC:-clang}}
case "$($compiler -dumpmachine)" in
    x86_64-*) ;;
    *)
        echo "modern 64-bit C build requires the x86-64 shell:" >&2
        echo "  nix develop path:.#modern64-c -c tools/build_modern64_c.sh" >&2
        exit 2
        ;;
esac

read -r -a sdl_cflags <<<"$(pkg-config --cflags sdl3)"
read -r -a sdl_libs <<<"$(pkg-config --libs sdl3)"

source_common=(
    "$compiler" -std=c89 -O2 -g -DQMAJIK_MODERN -DQMAJIK_MODERN64
    -Qunused-arguments
    "-DQMAJIK_DEFAULT_GAME_ROOT=\"$repo_root/original/game/qmajik\""
    -Dfar= -Dnear= -Dhuge= -Dinterrupt= -Dpascal= -Dcdecl=
    -D__HUGE__=1 -D__TURBOC__=0x0201
    -fshort-enums -fno-common -fno-zero-initialized-in-bss
    -Wno-unknown-pragmas
    -include "$repo_root/recomp/modern/qmajik_dos_abi.h"
    -I"$repo_root/recomp/source"
    -I"$repo_root/recomp/modern"
    -I"$repo_root/recomp/candidates"
    -I"$repo_root/recomp/toolchains/tc201/TC/INCLUDE"
    "${sdl_cflags[@]}"
)

host_common=(
    "$compiler" -std=c89 -O2 -g -DQMAJIK_MODERN -DQMAJIK_MODERN64
    -Qunused-arguments
    "-DQMAJIK_DEFAULT_GAME_ROOT=\"$repo_root/original/game/qmajik\""
    -I"$repo_root/recomp/modern"
    "${sdl_cflags[@]}"
)

objects=()
for source_file in "$repo_root"/recomp/source/*.c; do
    source_name=$(basename "$source_file" .c)
    object_file="$object_root/$source_name.o"
    printf 'compile %s\n' "$source_name" >&2
    "${source_common[@]}" -w -c "$source_file" -o "$object_file"
    objects+=("$object_file")
done

runtime_state_object="$object_root/qmajik_runtime_state.o"
"${source_common[@]}" -w -c \
    "$repo_root/recomp/modern/qmajik_runtime_state.c" \
    -o "$runtime_state_object"
objects+=("$runtime_state_object")

host_object="$object_root/qmajik_modern.o"
"${host_common[@]}" -w -c "$repo_root/recomp/modern/qmajik_modern.c" \
    -o "$host_object"
objects+=("$host_object")

"$compiler" -Qunused-arguments -g "${objects[@]}" "${sdl_libs[@]}" \
    -o "$build_root/qmajik-c-modern64"

file "$build_root/qmajik-c-modern64" | grep -q 'ELF 64-bit LSB'
printf '%s\n' "$build_root/qmajik-c-modern64"
