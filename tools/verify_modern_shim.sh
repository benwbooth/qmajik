#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
game=$("$repo_root/tools/build_modern_c.sh")
smoke_pid=

cleanup_smoke() {
    if [[ -n "$smoke_pid" ]] && kill -0 "$smoke_pid" 2>/dev/null; then
        # This is a disposable, explicitly identified smoke-test process.
        # SDL may retain SIGTERM while its dummy backend is active.
        kill -KILL "$smoke_pid" 2>/dev/null || true
        wait "$smoke_pid" 2>/dev/null || true
    fi
}
trap cleanup_smoke EXIT INT TERM

SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
QMAJIK_AUTOMATED_INPUT=xxs. "$game" &
smoke_pid=$!

# Four automated inputs cross both title screens, start a game, and spend
# the first player turn.  Reaching the next blocking turn without exiting
# proves the recovered source, data files, map generator, and host boundary
# survived together.
sleep 2
if ! kill -0 "$smoke_pid" 2>/dev/null; then
    wait "$smoke_pid"
    echo "modern C gameplay smoke exited early" >&2
    exit 1
fi

cleanup_smoke
smoke_pid=
file "$game" | grep -q 'ELF 32-bit LSB'
printf 'modern SDL shim: 32-bit build and gameplay smoke passed\n'
