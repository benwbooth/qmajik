#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
build_root="$repo_root/recomp/build/modern-tests"
mkdir -p "$build_root"

compiler=${QMAJIK_CC:-${CC:-clang}}
case "$($compiler -dumpmachine)" in
    i?86-*) ;;
    *)
        echo "modern host tests require the i686 shell:" >&2
        echo "  nix develop path:.#modern-c -c tools/test_modern_host.sh" >&2
        exit 2
        ;;
esac

read -r -a sdl_cflags <<<"$(pkg-config --cflags sdl3)"
read -r -a sdl_libs <<<"$(pkg-config --libs sdl3)"
"$compiler" -std=c89 -O2 -g -DQMAJIK_MODERN \
    "-DQMAJIK_DEFAULT_GAME_ROOT=\"$repo_root/original/game/qmajik\"" \
    -I"$repo_root/recomp/modern" "${sdl_cflags[@]}" \
    "$repo_root/tools/test_modern_host.c" "${sdl_libs[@]}" \
    -o "$build_root/test-modern-host"

SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "$build_root/test-modern-host"
