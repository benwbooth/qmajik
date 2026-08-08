#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
"$repo_root/tools/check_semantic_source_access.sh"
game=$("$repo_root/tools/build_modern64_c.sh")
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
sleep 5
if ! kill -0 "$smoke_pid" 2>/dev/null; then
    wait "$smoke_pid"
    echo "modern C gameplay smoke exited early" >&2
    exit 1
fi

cleanup_smoke
smoke_pid=

# Cross both intro waits, create the hero, enter the Shift+Q path, confirm it,
# and dismiss the farewell panel.  The dummy audio backend paces the complete
# recovered intro tune in real time, so leave enough margin for loaded hosts.
# The game exits with its recovered status 1.
set +e
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
QMAJIK_AUTOMATED_INPUT='xxsQy ' timeout 40s "$game"
quit_status=$?
set -e
if [[ $quit_status -ne 1 ]]; then
    echo "modern C quit smoke returned $quit_status instead of 1" >&2
    exit 1
fi

file "$game" | grep -q 'ELF 64-bit LSB'
printf 'modern x86-64 SDL shim: semantic access, gameplay, and quit smokes passed\n'
