#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
game_root=${QMAJIK_GAME_ROOT:-"$repo_root/original/game/qmajik"}
game_executable=${QMAJIK_C_GAME:-"$repo_root/recomp/build/modern-game/qmajik-c-modern"}

if [[ ! -x "$game_executable" ]]; then
    printf 'C game executable is missing: %s\n' "$game_executable" >&2
    printf 'Build it with the native SDL command documented in recomp/modern/README.md.\n' >&2
    exit 1
fi
if [[ ! -d "$game_root" ]]; then
    printf 'C game data directory is missing: %s\n' "$game_root" >&2
    exit 1
fi

# SDL2-compat currently crashes in this host's X11/Mesa path while creating a
# renderer.  Dummy video still exercises the recovered C game and its SDL
# input/timing/file boundary without entering that external driver failure.
: "${SDL_VIDEODRIVER:=dummy}"
: "${SDL_AUDIODRIVER:=dummy}"
export SDL_VIDEODRIVER SDL_AUDIODRIVER QMAJIK_GAME_ROOT="$game_root"

exec "$game_executable" "$@"
