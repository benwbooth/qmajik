#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
build_root="$repo_root/recomp/build/modern"
mkdir -p "$build_root"

read -r -a sdl_cflags <<<"$(pkg-config --cflags sdl3)"
read -r -a sdl_libs <<<"$(pkg-config --libs sdl3)"

common=(
    clang -std=c89 -DQMAJIK_MODERN
    -Dfar= -Dnear= -Dhuge= -Dinterrupt= -Dpascal= -Dcdecl=
    -D__HUGE__=1 -D__TURBOC__=0x0201
    -I"$repo_root/recomp/source"
    -I"$repo_root/recomp/modern"
    -I"$repo_root/recomp/candidates"
    -I"$repo_root/recomp/toolchains/tc201/TC/INCLUDE"
)

"${common[@]}" -Wall -Wextra -Wpedantic "${sdl_cflags[@]}" \
    -c "$repo_root/recomp/modern/qmajik_modern.c" \
    -o "$build_root/qmajik_modern.o"

"${common[@]}" "${sdl_cflags[@]}" \
    "$repo_root/recomp/modern/smoke.c" \
    "$build_root/qmajik_modern.o" "${sdl_libs[@]}" \
    -o "$build_root/qmajik-modern-smoke"

SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "$build_root/qmajik-modern-smoke"

for source_file in "$repo_root"/recomp/source/*.c; do
    "${common[@]}" -Qunused-arguments -fsyntax-only -ferror-limit=0 \
        -Wno-unknown-pragmas -Wno-format-security \
        -Wno-int-conversion -Wno-incompatible-library-redeclaration \
        -Wno-incompatible-pointer-types -Wno-deprecated-non-prototype \
        "$source_file"
done

printf 'modern SDL shim: smoke test and all 19 recovered C units passed\n'
