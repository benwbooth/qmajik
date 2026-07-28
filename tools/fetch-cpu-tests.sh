#!/usr/bin/env bash
# Fetch the hardware-derived 8088 instruction test vectors.
#
# These are captured from a real Intel 8088 by the SingleStepTests project:
# ~10,000 cases per opcode, each with full pre- and post-state. They are what
# lets us prove the interpreter correct BEFORE it ever boots the game, rather
# than discovering a flag bug three months later as mysterious game misbehaviour.
#
# 792 MB total, so this lands in testdata/ and is gitignored. Pass opcode names
# to fetch only part of it:
#
#   ./tools/fetch-cpu-tests.sh              # everything
#   ./tools/fetch-cpu-tests.sh 00 01 D0.4   # just these
set -euo pipefail

REPO="SingleStepTests/8088"
BRANCH="main"
RAW="https://raw.githubusercontent.com/${REPO}/${BRANCH}/v1"
DEST="$(cd "$(dirname "$0")/.." && pwd)/testdata/8088"

mkdir -p "$DEST"

fetch() {
    local name="$1"
    if [[ -s "$DEST/$name" ]]; then
        return 0
    fi
    curl -fsSL --retry 3 --retry-delay 2 -o "$DEST/$name.part" "$RAW/$name"
    mv "$DEST/$name.part" "$DEST/$name"
}

# metadata.json carries the per-opcode undefined-flag masks. Without it we
# would compare flag bits that real hardware leaves in an unspecified state.
echo "fetching metadata.json"
fetch metadata.json

if [[ $# -gt 0 ]]; then
    names=()
    for op in "$@"; do
        names+=("${op}.json.gz")
    done
else
    echo "listing v1/ ..."
    mapfile -t names < <(
        curl -fsSL "https://api.github.com/repos/${REPO}/contents/v1" |
            python3 -c "import json,sys; [print(f['name']) for f in json.load(sys.stdin) if f['name'].endswith('.json.gz')]"
    )
fi

total=${#names[@]}
echo "fetching $total opcode files into $DEST"
i=0
for name in "${names[@]}"; do
    i=$((i + 1))
    printf '\r  [%3d/%3d] %-16s' "$i" "$total" "$name"
    fetch "$name"
done
printf '\n'

du -sh "$DEST"
echo "run: cargo test -p x86 --release conformance -- --nocapture"
