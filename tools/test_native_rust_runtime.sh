#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
gameplay_log=$(mktemp)
load_log=$(mktemp)
quit_log=$(mktemp)
save_dir=$(mktemp -d)
save_path="$save_dir/savegame.json"
gameplay_pid=
rest_turn_count=4
movement_turn_count=8
scripted_keys=120,120,115,118
for key in 328 333 336 331 329 337 335 327; do
    scripted_keys+=,$key
done
# Seed 2 starts beside a Juggernaut.  Four rests are the longest deterministic
# sequence before its recovered combat schedule can kill the player.
for _ in $(seq 1 "$rest_turn_count"); do
    scripted_keys+=,46
done
# Reload the state captured before the movement sequence. The scheduler must
# restart from that exact tick instead of incrementing stale pre-load state.
scripted_keys+=,76

cleanup() {
    if [[ -n "$gameplay_pid" ]] && kill -0 "$gameplay_pid" 2>/dev/null; then
        kill -KILL "$gameplay_pid" 2>/dev/null || true
        wait "$gameplay_pid" 2>/dev/null || true
    fi
    rm -f "$gameplay_log" "$load_log" "$quit_log"
    rm -rf "$save_dir"
}
trap cleanup EXIT INT TERM

cargo build --release -p qmajik
game="$repo_root/target/release/qmajik"

# Cross both intro waits, start a new game, generate the dungeon, and spend a
# deterministic sequence of player turns by moving and resting.  The trace
# markers are emitted only when explicitly requested and distinguish gameplay
# from an earlier input wait.
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
QMAJIK_AUTOMATED_KEY_CODES="$scripted_keys" QMAJIK_RUNTIME_TRACE=1 \
QMAJIK_RANDOM_SEED=2 QMAJIK_AUTOMATED_FAST=1 QMAJIK_SAVE_PATH="$save_path" \
    "$game" >"$gameplay_log" 2>&1 &
gameplay_pid=$!

reached_gameplay=false
for _ in $(seq 1 300); do
    completed_rests=$(grep -c '^QMAJIK_RUNTIME player-rest-complete$' "$gameplay_log" || true)
    completed_steps=$(grep -c '^QMAJIK_RUNTIME player-step-complete$' "$gameplay_log" || true)
    if [[ $completed_rests -ge $rest_turn_count && $completed_steps -ge $movement_turn_count ]] \
        && grep -q '^QMAJIK_RUNTIME saved-game-loaded$' "$gameplay_log"; then
        reached_gameplay=true
        break
    fi
    if ! kill -0 "$gameplay_pid" 2>/dev/null; then
        wait "$gameplay_pid" || true
        cat "$gameplay_log" >&2
        echo "native Rust gameplay smoke exited before completing a player turn" >&2
        exit 1
    fi
    sleep 0.1
done

if [[ "$reached_gameplay" != true ]]; then
    cat "$gameplay_log" >&2
    echo "native Rust gameplay smoke did not complete a player turn" >&2
    exit 1
fi
grep -q '^QMAJIK_RUNTIME new-game-ready$' "$gameplay_log"
grep -q '^QMAJIK_RUNTIME level-generated$' "$gameplay_log"
grep -q '^QMAJIK_RUNTIME game-saved$' "$gameplay_log"
test -s "$save_path"
kill -KILL "$gameplay_pid" 2>/dev/null || true
wait "$gameplay_pid" 2>/dev/null || true
gameplay_pid=

# Start a fresh process, choose Load on the title menu, and prove the complete
# save survives process boundaries before taking the ordinary quit path.
set +e
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
QMAJIK_AUTOMATED_INPUT='xxlQy ' QMAJIK_RUNTIME_TRACE=1 \
QMAJIK_RANDOM_SEED=99 QMAJIK_AUTOMATED_FAST=1 QMAJIK_SAVE_PATH="$save_path" \
    timeout --kill-after=2s 30s "$game" \
    >"$load_log" 2>&1
load_status=$?
set -e
if [[ $load_status -ne 1 ]]; then
    cat "$load_log" >&2
    echo "native Rust title-load smoke returned $load_status instead of 1" >&2
    exit 1
fi
grep -q '^QMAJIK_RUNTIME saved-game-loaded$' "$load_log"
grep -q '^QMAJIK_RUNTIME quit-confirmed$' "$load_log"

# Repeat startup, enter the recovered Shift+Q path, confirm it, and dismiss the
# farewell panel.  The translated game deliberately exits with status 1.
set +e
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
QMAJIK_AUTOMATED_INPUT='xxsQy ' QMAJIK_RUNTIME_TRACE=1 QMAJIK_RANDOM_SEED=2 \
QMAJIK_AUTOMATED_FAST=1 \
    timeout --kill-after=2s 30s "$game" \
    >"$quit_log" 2>&1
quit_status=$?
set -e
if [[ $quit_status -ne 1 ]]; then
    cat "$quit_log" >&2
    echo "native Rust quit smoke returned $quit_status instead of 1" >&2
    exit 1
fi
grep -q '^QMAJIK_RUNTIME new-game-ready$' "$quit_log"
grep -q '^QMAJIK_RUNTIME level-generated$' "$quit_log"
grep -q '^QMAJIK_RUNTIME quit-confirmed$' "$quit_log"

file "$game" | grep -q 'ELF 64-bit LSB'
printf 'native Rust x86-64 SDL gameplay and quit smokes passed\n'
