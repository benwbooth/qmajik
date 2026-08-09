#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
c_game=${QMAJIK_C_GAME:-$repo_root/recomp/build/modern64-game/qmajik-c-modern64}
rust_game=${QMAJIK_RUST_GAME:-$repo_root/target/release/qmajik-native-app}
game_root=${QMAJIK_GAME_ROOT:-$repo_root/original/game/qmajik}
work_dir=$(mktemp -d)
c_pid=
rust_pid=

cleanup() {
    for pid in "$c_pid" "$rust_pid"; do
        if [[ -n "$pid" ]] && kill -0 "$pid" 2>/dev/null; then
            kill -KILL "$pid" 2>/dev/null || true
            wait "$pid" 2>/dev/null || true
        fi
    done
    rm -f \
        "$work_dir/startup.c.pgm" "$work_dir/startup.c.log" \
        "$work_dir/startup.rust.pgm" "$work_dir/startup.rust.log" \
        "$work_dir/rest1.c.pgm" "$work_dir/rest1.c.log" \
        "$work_dir/rest1.rust.pgm" "$work_dir/rest1.rust.log" \
        "$work_dir/rest2.c.pgm" "$work_dir/rest2.c.log" \
        "$work_dir/rest2.rust.pgm" "$work_dir/rest2.rust.log" \
        "$work_dir/rest3.c.pgm" "$work_dir/rest3.c.log" \
        "$work_dir/rest3.rust.pgm" "$work_dir/rest3.rust.log" \
        "$work_dir/rest4.c.pgm" "$work_dir/rest4.c.log" \
        "$work_dir/rest4.rust.pgm" "$work_dir/rest4.rust.log" \
        "$work_dir/movement.c.pgm" "$work_dir/movement.c.log" \
        "$work_dir/movement.rust.pgm" "$work_dir/movement.rust.log" \
        "$work_dir/pack.c.pgm" "$work_dir/pack.c.log" \
        "$work_dir/pack.rust.pgm" "$work_dir/pack.rust.log" \
        "$work_dir/equipment.c.pgm" "$work_dir/equipment.c.log" \
        "$work_dir/equipment.rust.pgm" "$work_dir/equipment.rust.log" \
        "$work_dir/options.c.pgm" "$work_dir/options.c.log" \
        "$work_dir/options.rust.pgm" "$work_dir/options.rust.log" \
        "$work_dir/help.c.pgm" "$work_dir/help.c.log" \
        "$work_dir/help.rust.pgm" "$work_dir/help.rust.log" \
        "$work_dir/status.c.pgm" "$work_dir/status.c.log" \
        "$work_dir/status.rust.pgm" "$work_dir/status.rust.log" \
        "$work_dir/cast.c.pgm" "$work_dir/cast.c.log" \
        "$work_dir/cast.rust.pgm" "$work_dir/cast.rust.log" \
        "$work_dir/wear.c.pgm" "$work_dir/wear.c.log" \
        "$work_dir/wear.rust.pgm" "$work_dir/wear.rust.log" \
        "$work_dir/get.c.pgm" "$work_dir/get.c.log" \
        "$work_dir/get.rust.pgm" "$work_dir/get.rust.log" \
        "$work_dir/drop.c.pgm" "$work_dir/drop.c.log" \
        "$work_dir/drop.rust.pgm" "$work_dir/drop.rust.log" \
        "$work_dir/throw.c.pgm" "$work_dir/throw.c.log" \
        "$work_dir/throw.rust.pgm" "$work_dir/throw.rust.log" \
        "$work_dir/read.c.pgm" "$work_dir/read.c.log" \
        "$work_dir/read.rust.pgm" "$work_dir/read.rust.log" \
        "$work_dir/eat.c.pgm" "$work_dir/eat.c.log" \
        "$work_dir/eat.rust.pgm" "$work_dir/eat.rust.log"
    rmdir "$work_dir" 2>/dev/null || true
}
trap cleanup EXIT INT TERM

for game in "$c_game" "$rust_game"; do
    if [[ ! -x "$game" ]]; then
        echo "frame-parity binary is missing or not executable: $game" >&2
        echo "build the modern C and native Rust release games first" >&2
        exit 2
    fi
done

wait_for_frame() {
    local pid=$1
    local frame=$2
    local log=$3
    local implementation=$4

    for _ in $(seq 1 300); do
        if [[ -s "$frame" ]]; then
            return
        fi
        if ! kill -0 "$pid" 2>/dev/null; then
            wait "$pid" 2>/dev/null || true
            cat "$log" >&2
            echo "$implementation exited before producing its first gameplay frame" >&2
            exit 1
        fi
        sleep 0.1
    done
    cat "$log" >&2
    echo "$implementation did not produce its first gameplay frame" >&2
    exit 1
}

case_names=(
    startup rest1 rest2 rest3 rest4 movement pack equipment options help
    status cast wear get drop throw read eat
)
case_inputs=(xxs xxs. xxs.. xxs... xxs.... '' '' '' '' '' '' '' '' '' '' '' '' '')
case_key_codes=(
    '' '' '' '' ''
    '120,120,115,328,333,336,331,329,337,335,327'
    '120,120,115,105,27'
    '120,120,115,101,27'
    '120,120,115,79,27'
    '120,120,115,63,120'
    '120,120,115,83,27'
    '120,120,115,99,27'
    '120,120,115,119,27'
    '120,120,115,103,27'
    '120,120,115,100,27'
    '120,120,115,116,27'
    '120,120,115,82,27'
    '120,120,115,69,27'
)
case_hashes=(
    0ac9a18c93f07fc66a8770cfba1f656319cac041aa254cc6fe479bc900fe5157
    359c1d6e78716958542049873fcfa30dd4575a4c09ad49d46a499a4fbd8b8ed5
    2704d00a84b78ffac5e0073427fc3ea757c36b7d778cba8ffb323920cafacaed
    20ba08296f3157d1016a640c491985845d6ea1f7c827f46da65bc05347128c6c
    f769832dcc75fe4b256959ebe95bb9068d9506fa42716140c30dfec8720b17cc
    523b58b5f3d95335962fc0db782eae17eeccfa423118c8ef2eb0d492c494996d
    d65ab9b92fc2e35bf604b84753a50aa3e5f58347a69c8a0f73ce64a0b12c0c4a
    ba97be45bba2aa9015eb650be57324f6a9be24b42536b2f8d40beefaba73a98d
    54dcd5d1e2f45d329d94259fa2a2d23963b298ad0614407fbf8ef04edce0a552
    7d595aa46454807f8271c4c28fc864c0c122adecdeb65b635025f14e5118b6b6
    edab2520ed74fa2cbf535d2476b6446f7ac99c7f0ee7396ec3527b4757a84a99
    0ff89e93af2bbc0b7b7b8e27a0fae452996b17fb5e58261824ab949bc5cf225b
    b8dcdba7e0dc7b994992e8a6a1e994910d12654c6729851c0ad39bb121fc30b6
    386e1ced12e4531a7a0167deb4ccbaa885739efd5b2044da0050d2579a7adbd8
    41fc9873a452a500ce12eea2e1e7ea8b3c614c4bcf9e05671055b39d0cbb8bdc
    f83c5ecb968b4e6b54532e456e7d6c82ac2012956758bbf7e6ba2629b896661d
    84097acbfa8a530785843b662b195f0da1dc1373eafd67fa43eb6032610eceb4
    d24a0a0048785bcf931b1611e44902913a57b99e8f244d5896408aa49f268135
)

for index in "${!case_names[@]}"; do
    case_name=${case_names[$index]}
    input=${case_inputs[$index]}
    key_codes=${case_key_codes[$index]}
    expected_hash=${case_hashes[$index]}
    c_frame="$work_dir/$case_name.c.pgm"
    c_log="$work_dir/$case_name.c.log"
    rust_frame="$work_dir/$case_name.rust.pgm"
    rust_log="$work_dir/$case_name.rust.log"

    input_environment=(QMAJIK_AUTOMATED_INPUT="$input")
    if [[ -n "$key_codes" ]]; then
        input_environment=(QMAJIK_AUTOMATED_KEY_CODES="$key_codes")
    fi

    env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "${input_environment[@]}" QMAJIK_RANDOM_SEED=2 \
    QMAJIK_AUTOMATED_FAST=1 QMAJIK_FRAME_DUMP="$c_frame" \
        "$c_game" "$game_root" >"$c_log" 2>&1 &
    c_pid=$!
    wait_for_frame "$c_pid" "$c_frame" "$c_log" "modern C game ($case_name)"
    kill -KILL "$c_pid" 2>/dev/null || true
    wait "$c_pid" 2>/dev/null || true
    c_pid=

    env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    "${input_environment[@]}" \
    QMAJIK_RANDOM_SEED=2 \
    QMAJIK_AUTOMATED_FAST=1 QMAJIK_FRAME_DUMP="$rust_frame" \
        "$rust_game" "$game_root" >"$rust_log" 2>&1 &
    rust_pid=$!
    wait_for_frame "$rust_pid" "$rust_frame" "$rust_log" \
        "native Rust game ($case_name)"
    kill -KILL "$rust_pid" 2>/dev/null || true
    wait "$rust_pid" 2>/dev/null || true
    rust_pid=

    c_hash=$(sha256sum "$c_frame" | cut -d' ' -f1)
    rust_hash=$(sha256sum "$rust_frame" | cut -d' ' -f1)
    if [[ "$c_hash" != "$expected_hash" ]]; then
        echo "modern C $case_name frame hash changed: $c_hash" >&2
        exit 1
    fi
    if [[ "$rust_hash" != "$expected_hash" ]]; then
        echo "native Rust $case_name frame hash changed: $rust_hash" >&2
        exit 1
    fi
    cmp "$c_frame" "$rust_frame"
    printf 'native Rust/C %-7s frame matched exactly: %s\n' \
        "$case_name" "$expected_hash"
done
